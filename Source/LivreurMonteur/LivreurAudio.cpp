#include "LivreurAudio.h"
#include "LivreurGameState.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

// ---------------------------------------------------------------------------
// Petit synthétiseur (mono, 22 050 Hz)
// ---------------------------------------------------------------------------

namespace
{
	const float AuTwoPi = 6.28318530718f;
	float GAuMusicVolume = 0.6f;
	float GAuSfxVolume = 1.f;

	enum EAuShape { AuSine, AuSquare, AuSaw, AuTriangle };

	int32 AuSamples(float Seconds) { return FMath::Max(1, FMath::RoundToInt(Seconds * LivreurAudio::SampleRate)); }
	float AuMidi(float Note) { return 440.f * FMath::Pow(2.f, (Note - 69.f) / 12.f); }

	float AuWave(EAuShape Shape, float Phase)
	{
		const float Frac = Phase / AuTwoPi - FMath::FloorToFloat(Phase / AuTwoPi);
		switch (Shape)
		{
		case AuSquare:   return Frac < 0.5f ? 0.6f : -0.6f;
		case AuSaw:      return (2.f * Frac - 1.f) * 0.6f;
		case AuTriangle: return 4.f * FMath::Abs(Frac - 0.5f) - 1.f;
		default:         return FMath::Sin(Phase);
		}
	}

	/**
	 * Ajoute une note : fréquence glissant de F0 à F1, attaque linéaire puis décroissance (Curve : 1 linéaire, 3 rapide).
	 * bWrap : la fin d'une note qui dépasse le tampon reprend au début (boucles sans coupure).
	 */
	void AuTone(TArray<float>& B, float T0, float Dur, float F0, float F1, EAuShape Shape, float Vol,
		float Attack = 0.005f, float Curve = 2.f, bool bWrap = false, float Vibrato = 0.f)
	{
		const int32 Start = AuSamples(T0) - 1;
		const int32 Len = AuSamples(Dur);
		float Phase = 0.f;
		for (int32 i = 0; i < Len; ++i)
		{
			int32 Idx = Start + i;
			if (Idx >= B.Num())
			{
				if (!bWrap) { break; }
				Idx %= B.Num();
			}
			if (Idx < 0) { continue; }
			const float T = (float)i / LivreurAudio::SampleRate;
			const float A = i / (float)Len;
			const float Freq = FMath::Lerp(F0, F1, A) * (1.f + Vibrato * FMath::Sin(AuTwoPi * 5.5f * T));
			Phase += AuTwoPi * Freq / LivreurAudio::SampleRate;
			const float Env = FMath::Min(1.f, T / FMath::Max(Attack, 0.0005f)) * FMath::Pow(1.f - A, Curve);
			B[Idx] += AuWave(Shape, Phase) * Env * Vol;
		}
	}

	/** Bruit filtré : Lowpass proche de 0 = sourd, 1 = brillant. bHighpass : ne garde que les aigus (cymbales). */
	void AuNoise(TArray<float>& B, float T0, float Dur, float Vol, float Lowpass, FRandomStream& Rand,
		float Curve = 2.f, bool bWrap = false, bool bHighpass = false)
	{
		const int32 Start = AuSamples(T0) - 1;
		const int32 Len = AuSamples(Dur);
		float Low = 0.f;
		for (int32 i = 0; i < Len; ++i)
		{
			int32 Idx = Start + i;
			if (Idx >= B.Num())
			{
				if (!bWrap) { break; }
				Idx %= B.Num();
			}
			if (Idx < 0) { continue; }
			const float X = Rand.FRandRange(-1.f, 1.f);
			Low += Lowpass * (X - Low);
			const float S = bHighpass ? (X - Low) : Low;
			const float A = i / (float)Len;
			const float Env = FMath::Min(1.f, i / 30.f) * FMath::Pow(1.f - A, Curve);
			B[Idx] += S * Env * Vol;
		}
	}

	TArray<int16> AuToPCM(const TArray<float>& B, float Peak = 0.85f)
	{
		float Max = 0.0001f;
		for (float S : B) { Max = FMath::Max(Max, FMath::Abs(S)); }
		const float Gain = Peak * 32767.f / Max;
		TArray<int16> Out;
		Out.SetNumUninitialized(B.Num());
		for (int32 i = 0; i < B.Num(); ++i)
		{
			Out[i] = (int16)FMath::Clamp(FMath::RoundToInt(B[i] * Gain), -32767, 32767);
		}
		return Out;
	}

	TArray<int16> AuMakeSfx(ELivreurSound Sound)
	{
		FRandomStream R(1000 + (int32)Sound);
		TArray<float> B;
		auto Len = [&B](float Seconds) { B.SetNumZeroed(AuSamples(Seconds)); };
		float Peak = 0.85f;

		switch (Sound)
		{
		case ELivreurSound::Click:
			Len(0.06f);
			AuTone(B, 0.f, 0.05f, 1500.f, 1300.f, AuSine, 0.6f, 0.001f, 3.f);
			Peak = 0.45f;
			break;
		case ELivreurSound::PickUp:
			Len(0.18f);
			AuTone(B, 0.f, 0.14f, 300.f, 620.f, AuTriangle, 0.5f, 0.005f, 1.5f);
			AuNoise(B, 0.f, 0.06f, 0.4f, 0.25f, R, 3.f);
			Peak = 0.55f;
			break;
		case ELivreurSound::Drop:
			Len(0.25f);
			AuNoise(B, 0.f, 0.2f, 1.f, 0.08f, R, 3.f);
			AuTone(B, 0.f, 0.18f, 130.f, 55.f, AuSine, 0.9f, 0.002f, 3.f);
			Peak = 0.7f;
			break;
		case ELivreurSound::Load:
			Len(0.35f);
			AuNoise(B, 0.f, 0.2f, 1.f, 0.1f, R, 3.f);
			AuTone(B, 0.f, 0.16f, 140.f, 60.f, AuSine, 0.8f, 0.002f, 3.f);
			AuTone(B, 0.09f, 0.12f, 420.f, 380.f, AuSquare, 0.25f, 0.001f, 4.f);
			AuTone(B, 0.09f, 0.18f, 1240.f, 1200.f, AuSine, 0.12f, 0.001f, 3.f);
			Peak = 0.7f;
			break;
		case ELivreurSound::Cutter:
			Len(0.45f);
			for (int32 i = 0; i < 9; ++i)
			{
				AuNoise(B, i * 0.045f, 0.05f, 0.7f, 0.55f, R, 1.5f);
			}
			AuNoise(B, 0.f, 0.42f, 0.25f, 0.9f, R, 1.f, false, true);
			Peak = 0.55f;
			break;
		case ELivreurSound::Screw:
			Len(0.5f);
			AuTone(B, 0.f, 0.48f, 150.f, 210.f, AuSaw, 0.5f, 0.03f, 0.6f, false, 0.03f);
			AuTone(B, 0.f, 0.48f, 300.f, 420.f, AuSquare, 0.12f, 0.03f, 0.6f);
			AuNoise(B, 0.f, 0.48f, 0.12f, 0.6f, R, 0.6f);
			Peak = 0.5f;
			break;
		case ELivreurSound::Allen:
			Len(0.5f);
			for (int32 i = 0; i < 6; ++i)
			{
				AuNoise(B, i * 0.075f, 0.018f, 0.8f, 0.7f, R, 2.f);
				AuTone(B, i * 0.075f, 0.02f, 2600.f, 2400.f, AuSine, 0.35f, 0.0005f, 3.f);
			}
			Peak = 0.55f;
			break;
		case ELivreurSound::Hammer:
			Len(0.45f);
			for (int32 i = 0; i < 2; ++i)
			{
				AuTone(B, i * 0.22f, 0.14f, 190.f, 85.f, AuSine, 1.f, 0.001f, 4.f);
				AuNoise(B, i * 0.22f, 0.06f, 0.6f, 0.35f, R, 3.f);
				AuTone(B, i * 0.22f, 0.05f, 900.f, 800.f, AuTriangle, 0.25f, 0.0005f, 4.f);
			}
			Peak = 0.75f;
			break;
		case ELivreurSound::Hands:
			Len(0.25f);
			AuTone(B, 0.f, 0.07f, 900.f, 600.f, AuTriangle, 0.6f, 0.001f, 4.f);
			AuNoise(B, 0.f, 0.03f, 0.4f, 0.5f, R, 3.f);
			AuTone(B, 0.11f, 0.06f, 1250.f, 1100.f, AuTriangle, 0.45f, 0.001f, 4.f);
			Peak = 0.5f;
			break;
		case ELivreurSound::StepWrong:
			Len(0.4f);
			AuTone(B, 0.f, 0.38f, 110.f, 104.f, AuSquare, 0.4f, 0.005f, 1.f);
			AuTone(B, 0.f, 0.38f, 117.f, 111.f, AuSquare, 0.3f, 0.005f, 1.f);
			Peak = 0.5f;
			break;
		case ELivreurSound::FurnitureDone:
		{
			Len(1.f);
			const float Notes[] = { 72.f, 76.f, 79.f, 84.f };
			for (int32 i = 0; i < 4; ++i)
			{
				const float Dur = i == 3 ? 0.6f : 0.25f;
				AuTone(B, i * 0.1f, Dur, AuMidi(Notes[i]), AuMidi(Notes[i]), AuTriangle, 0.5f, 0.004f, 2.f);
				AuTone(B, i * 0.1f, Dur, AuMidi(Notes[i] + 12.f), AuMidi(Notes[i] + 12.f), AuSine, 0.2f, 0.004f, 2.5f);
			}
			Peak = 0.6f;
			break;
		}
		case ELivreurSound::Placed:
			Len(0.5f);
			AuTone(B, 0.f, 0.15f, AuMidi(79.f), AuMidi(79.f), AuSine, 0.6f, 0.003f, 2.f);
			AuTone(B, 0.12f, 0.35f, AuMidi(84.f), AuMidi(84.f), AuSine, 0.6f, 0.003f, 2.f);
			Peak = 0.55f;
			break;
		case ELivreurSound::OrderAccepted:
			Len(1.f);
			AuTone(B, 0.f, 0.6f, AuMidi(88.f), AuMidi(88.f), AuSine, 0.6f, 0.002f, 2.5f);
			AuTone(B, 0.f, 0.6f, AuMidi(100.f), AuMidi(100.f), AuSine, 0.15f, 0.002f, 3.f);
			AuTone(B, 0.32f, 0.65f, AuMidi(84.f), AuMidi(84.f), AuSine, 0.6f, 0.002f, 2.5f);
			AuTone(B, 0.32f, 0.65f, AuMidi(96.f), AuMidi(96.f), AuSine, 0.15f, 0.002f, 3.f);
			Peak = 0.6f;
			break;
		case ELivreurSound::DeliveryDone:
		{
			Len(1.3f);
			AuNoise(B, 0.f, 0.06f, 0.5f, 0.9f, R, 2.f, false, true);
			const float Bells[] = { 2093.f, 2637.f, 3136.f };
			for (float F : Bells)
			{
				AuTone(B, 0.05f, 0.9f, F, F, AuSine, 0.3f, 0.002f, 3.f);
			}
			for (int32 i = 0; i < 6; ++i)
			{
				const float F = (i % 2 == 0) ? 4200.f : 5100.f;
				AuTone(B, 0.2f + i * 0.07f, 0.12f, F, F, AuSine, 0.15f, 0.001f, 3.f);
			}
			const float Notes[] = { 72.f, 76.f, 79.f, 84.f };
			for (int32 i = 0; i < 4; ++i)
			{
				AuTone(B, 0.45f + i * 0.09f, 0.5f, AuMidi(Notes[i]), AuMidi(Notes[i]), AuTriangle, 0.3f, 0.003f, 2.f);
			}
			Peak = 0.65f;
			break;
		}
		case ELivreurSound::LevelUp:
		{
			Len(1.8f);
			const float Notes[] = { 72.f, 76.f, 79.f, 84.f, 88.f, 91.f };
			for (int32 i = 0; i < 6; ++i)
			{
				AuTone(B, i * 0.08f, 0.2f, AuMidi(Notes[i]), AuMidi(Notes[i]), AuSquare, 0.25f, 0.002f, 2.f);
			}
			const float Chord[] = { 72.f, 76.f, 79.f, 84.f };
			for (float N : Chord)
			{
				AuTone(B, 0.5f, 1.2f, AuMidi(N), AuMidi(N), AuTriangle, 0.3f, 0.01f, 1.5f, false, 0.004f);
			}
			Peak = 0.65f;
			break;
		}
		case ELivreurSound::Upgrade:
			Len(1.2f);
			AuTone(B, 0.f, 0.45f, 180.f, 760.f, AuSaw, 0.4f, 0.01f, 0.8f);
			AuNoise(B, 0.f, 0.45f, 0.15f, 0.5f, R, 1.f);
			AuTone(B, 0.45f, 0.7f, AuMidi(84.f), AuMidi(84.f), AuSine, 0.5f, 0.002f, 2.f);
			AuTone(B, 0.45f, 0.7f, AuMidi(91.f), AuMidi(91.f), AuSine, 0.3f, 0.002f, 2.f);
			Peak = 0.6f;
			break;
		case ELivreurSound::Crash:
			Len(0.8f);
			AuNoise(B, 0.f, 0.7f, 1.f, 0.15f, R, 2.f);
			AuTone(B, 0.f, 0.5f, 75.f, 38.f, AuSine, 1.f, 0.001f, 2.f);
			AuTone(B, 0.f, 0.35f, 330.f, 300.f, AuSquare, 0.15f, 0.001f, 3.f);
			AuTone(B, 0.f, 0.35f, 470.f, 430.f, AuSquare, 0.12f, 0.001f, 3.f);
			Peak = 0.9f;
			break;
		case ELivreurSound::Recycle:
			Len(0.5f);
			for (int32 i = 0; i < 10; ++i)
			{
				AuNoise(B, R.FRandRange(0.f, 0.38f), 0.05f, R.FRandRange(0.4f, 0.9f), 0.45f, R, 2.f);
			}
			AuTone(B, 0.3f, 0.15f, 120.f, 70.f, AuSine, 0.6f, 0.002f, 3.f);
			Peak = 0.6f;
			break;
		case ELivreurSound::Door:
			Len(0.3f);
			AuTone(B, 0.f, 0.14f, 110.f, 70.f, AuSine, 0.9f, 0.001f, 3.f);
			AuNoise(B, 0.f, 0.06f, 0.5f, 0.2f, R, 3.f);
			AuTone(B, 0.1f, 0.03f, 1800.f, 1700.f, AuSquare, 0.15f, 0.0005f, 3.f);
			Peak = 0.65f;
			break;
		case ELivreurSound::Horn:
			// Double klaxon de voiture (deux notes désaccordées)
			Len(0.75f);
			for (int32 i = 0; i < 2; ++i)
			{
				const float T0 = i * 0.32f;
				AuTone(B, T0, 0.26f, 392.f, 392.f, AuSquare, 0.35f, 0.01f, 0.4f);
				AuTone(B, T0, 0.26f, 494.f, 494.f, AuSquare, 0.3f, 0.01f, 0.4f);
				AuTone(B, T0, 0.26f, 196.f, 196.f, AuSaw, 0.2f, 0.01f, 0.4f);
			}
			Peak = 0.55f;
			break;
		case ELivreurSound::Bird:
			// Gazouillis : petites montées rapides
			Len(0.9f);
			for (int32 i = 0; i < 5; ++i)
			{
				const float T0 = i * 0.15f + R.FRandRange(0.f, 0.04f);
				const float F = R.FRandRange(2600.f, 3600.f);
				AuTone(B, T0, 0.09f, F, F * R.FRandRange(1.2f, 1.5f), AuSine, 0.5f, 0.004f, 2.5f, false, 0.02f);
			}
			Peak = 0.4f;
			break;
		case ELivreurSound::Bark:
			// Aboiement : deux "ouaf"
			Len(0.6f);
			for (int32 i = 0; i < 2; ++i)
			{
				const float T0 = i * 0.26f;
				AuTone(B, T0, 0.14f, 520.f, 330.f, AuSaw, 0.6f, 0.004f, 2.f);
				AuTone(B, T0, 0.14f, 260.f, 170.f, AuSquare, 0.3f, 0.004f, 2.f);
				AuNoise(B, T0, 0.1f, 0.35f, 0.35f, R, 2.f);
			}
			Peak = 0.6f;
			break;
		default:
			Len(0.05f);
			break;
		}
		return AuToPCM(B, Peak);
	}

	// ---- Musique ----

	struct FAuNote { float Beat; float Midi; float Length; };

	void AuChordTones(int32 Quality, TArray<float>& Out, float Root)
	{
		// 0 : maj7, 1 : m7, 2 : 7 (dominante)
		static const float Maj7[] = { 0.f, 4.f, 7.f, 11.f };
		static const float Min7[] = { 0.f, 3.f, 7.f, 10.f };
		static const float Dom7[] = { 0.f, 4.f, 7.f, 10.f };
		const float* T = Quality == 0 ? Maj7 : (Quality == 1 ? Min7 : Dom7);
		Out.Reset();
		for (int32 i = 0; i < 4; ++i) { Out.Add(Root + T[i]); }
	}

	TArray<int16> AuMakeGameMusic()
	{
		const float Bpm = 116.f;
		const float Beat = 60.f / Bpm;
		const int32 Bars = 8;
		TArray<float> B;
		B.SetNumZeroed(AuSamples(Bars * 4 * Beat));
		FRandomStream R(42);

		// Accords : racine (octave 3) et qualité
		const float Roots[] = { 48.f, 45.f, 50.f, 43.f, 53.f, 52.f, 50.f, 43.f };
		const int32 Quals[] = { 0, 1, 1, 2, 0, 1, 1, 2 };
		const TArray<TArray<FAuNote>> Melody = {
			{ { 0.f, 76.f, 0.5f }, { 0.5f, 79.f, 0.5f }, { 1.f, 84.f, 1.f }, { 2.5f, 83.f, 0.5f }, { 3.f, 79.f, 1.f } },
			{ { 0.f, 76.f, 0.5f }, { 0.5f, 72.f, 0.5f }, { 1.f, 76.f, 0.5f }, { 1.5f, 79.f, 1.5f }, { 3.5f, 81.f, 0.5f } },
			{ { 0.f, 77.f, 0.5f }, { 0.5f, 81.f, 0.5f }, { 1.f, 84.f, 1.f }, { 2.f, 81.f, 0.5f }, { 2.5f, 77.f, 0.5f }, { 3.f, 74.f, 1.f } },
			{ { 0.f, 79.f, 1.5f }, { 1.5f, 77.f, 0.5f }, { 2.f, 74.f, 0.5f }, { 2.5f, 71.f, 0.5f }, { 3.f, 67.f, 1.f } },
			{ { 0.f, 77.f, 0.5f }, { 0.5f, 81.f, 0.5f }, { 1.f, 84.f, 0.5f }, { 1.5f, 88.f, 1.5f }, { 3.f, 84.f, 1.f } },
			{ { 0.f, 83.f, 0.5f }, { 0.5f, 79.f, 0.5f }, { 1.f, 76.f, 1.f }, { 2.f, 79.f, 0.5f }, { 2.5f, 83.f, 1.5f } },
			{ { 0.f, 81.f, 0.5f }, { 0.5f, 77.f, 0.5f }, { 1.f, 74.f, 0.5f }, { 1.5f, 77.f, 0.5f }, { 2.f, 81.f, 1.f }, { 3.f, 84.f, 1.f } },
			{ { 0.f, 83.f, 0.5f }, { 0.5f, 81.f, 0.5f }, { 1.f, 79.f, 0.5f }, { 1.5f, 77.f, 0.5f }, { 2.f, 74.f, 1.f }, { 3.f, 71.f, 1.f } },
		};

		TArray<float> Chord;
		for (int32 Bar = 0; Bar < Bars; ++Bar)
		{
			const float T0 = Bar * 4 * Beat;
			AuChordTones(Quals[Bar], Chord, Roots[Bar]);

			// Batterie
			for (int32 b = 0; b < 4; ++b)
			{
				const float T = T0 + b * Beat;
				if (b % 2 == 0)
				{
					AuTone(B, T, 0.2f, 110.f, 45.f, AuSine, 0.9f, 0.001f, 3.f, true);
				}
				else
				{
					AuNoise(B, T, 0.13f, 0.32f, 0.5f, R, 3.f, true);
					AuTone(B, T, 0.08f, 190.f, 170.f, AuTriangle, 0.18f, 0.001f, 3.f, true);
				}
				for (int32 h = 0; h < 2; ++h)
				{
					AuNoise(B, T + h * Beat * 0.5f, 0.035f, h == 1 ? 0.14f : 0.09f, 0.6f, R, 3.f, true, true);
				}
			}
			// Basse funky (croches)
			const float BassPattern[] = { 0.f, 0.f, 7.f, 12.f, 0.f, 10.f, 7.f, 5.f };
			for (int32 e = 0; e < 8; ++e)
			{
				if (e == 3 && Bar % 2 == 1) { continue; }
				const float F = AuMidi(Roots[Bar] - 12.f + BassPattern[e]);
				AuTone(B, T0 + e * Beat * 0.5f, Beat * 0.45f, F, F, AuTriangle, 0.45f, 0.004f, 1.5f, true);
			}
			// Accords plaqués sur les contretemps + nappe douce
			for (int32 s = 0; s < 2; ++s)
			{
				const float T = T0 + (1.5f + s * 2.f) * Beat;
				for (float N : Chord)
				{
					AuTone(B, T, Beat * 0.35f, AuMidi(N + 12.f), AuMidi(N + 12.f), AuSquare, 0.05f, 0.003f, 2.f, true);
				}
			}
			for (float N : Chord)
			{
				AuTone(B, T0, 4 * Beat, AuMidi(N + 12.f), AuMidi(N + 12.f), AuSine, 0.035f, 0.15f, 0.4f, true);
			}
			// Mélodie
			for (const FAuNote& Note : Melody[Bar])
			{
				const float F = AuMidi(Note.Midi);
				AuTone(B, T0 + Note.Beat * Beat, Note.Length * Beat * 0.95f, F, F, AuTriangle, 0.2f, 0.01f, 1.2f, true, 0.003f);
				AuTone(B, T0 + Note.Beat * Beat, Note.Length * Beat * 0.95f, F * 2.f, F * 2.f, AuSine, 0.05f, 0.01f, 1.5f, true);
			}
		}
		return AuToPCM(B, 0.8f);
	}

	TArray<int16> AuMakeMenuMusic()
	{
		const float Bpm = 84.f;
		const float Beat = 60.f / Bpm;
		const int32 Bars = 8;
		TArray<float> B;
		B.SetNumZeroed(AuSamples(Bars * 4 * Beat));
		FRandomStream R(7);

		const float Roots[] = { 53.f, 52.f, 50.f, 48.f, 53.f, 52.f, 50.f, 43.f };
		const int32 Quals[] = { 0, 1, 1, 0, 0, 1, 1, 2 };
		const TArray<TArray<FAuNote>> Melody = {
			{ { 0.f, 81.f, 1.5f }, { 2.f, 79.f, 1.f }, { 3.f, 76.f, 1.f } },
			{ { 0.f, 79.f, 2.f }, { 2.5f, 76.f, 0.5f }, { 3.f, 74.f, 1.f } },
			{ { 0.f, 77.f, 1.f }, { 1.f, 76.f, 1.f }, { 2.f, 74.f, 2.f } },
			{ { 0.f, 72.f, 3.f }, { 3.f, 74.f, 1.f } },
			{ { 0.f, 84.f, 1.5f }, { 2.f, 81.f, 1.f }, { 3.f, 79.f, 1.f } },
			{ { 0.f, 83.f, 2.f }, { 2.5f, 79.f, 0.5f }, { 3.f, 76.f, 1.f } },
			{ { 0.f, 77.f, 1.f }, { 1.f, 79.f, 1.f }, { 2.f, 81.f, 2.f } },
			{ { 0.f, 79.f, 3.f }, { 3.f, 76.f, 1.f } },
		};

		TArray<float> Chord;
		for (int32 Bar = 0; Bar < Bars; ++Bar)
		{
			const float T0 = Bar * 4 * Beat;
			AuChordTones(Quals[Bar], Chord, Roots[Bar]);
			// Pied léger et "rim" sur 2 et 4
			AuTone(B, T0, 0.25f, 90.f, 45.f, AuSine, 0.55f, 0.002f, 3.f, true);
			AuTone(B, T0 + 2.5f * Beat, 0.25f, 90.f, 45.f, AuSine, 0.4f, 0.002f, 3.f, true);
			for (int32 b = 1; b < 4; b += 2)
			{
				AuNoise(B, T0 + b * Beat, 0.05f, 0.18f, 0.7f, R, 3.f, true, true);
				AuTone(B, T0 + b * Beat, 0.03f, 1700.f, 1600.f, AuTriangle, 0.06f, 0.0005f, 3.f, true);
			}
			for (int32 e = 0; e < 8; ++e)
			{
				AuNoise(B, T0 + e * Beat * 0.5f, 0.03f, 0.05f, 0.7f, R, 3.f, true, true);
			}
			// Basse ronde
			const float F0 = AuMidi(Roots[Bar] - 12.f);
			AuTone(B, T0, 1.8f * Beat, F0, F0, AuSine, 0.5f, 0.01f, 1.f, true);
			AuTone(B, T0 + 2.f * Beat, 1.f * Beat, AuMidi(Roots[Bar] - 5.f), AuMidi(Roots[Bar] - 5.f), AuSine, 0.4f, 0.01f, 1.f, true);
			AuTone(B, T0 + 3.f * Beat, 1.f * Beat, F0, F0, AuSine, 0.4f, 0.01f, 1.f, true);
			// Piano électrique : accords arpégés doucement
			for (int32 i = 0; i < 4; ++i)
			{
				const float N = Chord[i] + 12.f;
				AuTone(B, T0 + i * 0.04f, 3.5f * Beat, AuMidi(N), AuMidi(N), AuSine, 0.07f, 0.005f, 1.8f, true, 0.002f);
				AuTone(B, T0 + i * 0.04f, 1.5f * Beat, AuMidi(N) * 2.f, AuMidi(N) * 2.f, AuSine, 0.02f, 0.005f, 3.f, true);
			}
			// Mélodie
			for (const FAuNote& Note : Melody[Bar])
			{
				const float F = AuMidi(Note.Midi);
				AuTone(B, T0 + Note.Beat * Beat, Note.Length * Beat, F, F, AuSine, 0.18f, 0.01f, 1.4f, true, 0.004f);
				AuTone(B, T0 + Note.Beat * Beat, Note.Length * Beat * 0.6f, F * 3.f, F * 3.f, AuSine, 0.02f, 0.005f, 3.f, true);
			}
		}
		return AuToPCM(B, 0.75f);
	}

	TArray<int16> AuMakeEngine()
	{
		// 1 seconde exacte : 45 Hz et 15 Hz font un nombre entier de cycles, la boucle est donc continue.
		TArray<float> B;
		B.SetNumZeroed(LivreurAudio::SampleRate);
		FRandomStream R(99);
		float Low = 0.f;
		for (int32 i = 0; i < B.Num(); ++i)
		{
			const float T = (float)i / LivreurAudio::SampleRate;
			float S = 0.f;
			for (int32 k = 1; k <= 6; ++k)
			{
				S += FMath::Sin(AuTwoPi * 45.f * k * T + k * 0.7f) / k;
			}
			const float Am = 0.75f + 0.25f * FMath::Sin(AuTwoPi * 15.f * T);
			Low += 0.08f * (R.FRandRange(-1.f, 1.f) - Low);
			B[i] = S * Am * 0.6f + Low * 0.8f;
		}
		return AuToPCM(B, 0.6f);
	}

	const TArray<int16>& AuGetSfx(ELivreurSound Sound)
	{
		static TArray<TArray<int16>> Cache;
		if (Cache.Num() == 0)
		{
			Cache.SetNum((int32)ELivreurSound::Count);
		}
		const int32 I = FMath::Clamp((int32)Sound, 0, (int32)ELivreurSound::Count - 1);
		if (Cache[I].Num() == 0)
		{
			Cache[I] = AuMakeSfx((ELivreurSound)I);
		}
		return Cache[I];
	}

	USoundWaveProcedural* AuMakeWave()
	{
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
		Wave->SetSampleRate(LivreurAudio::SampleRate);
		Wave->NumChannels = 1;
		Wave->Duration = INDEFINITELY_LOOPING_DURATION;
		Wave->bLooping = false;
		Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		return Wave;
	}

	USoundAttenuation* AuGetAttenuation(bool bLarge)
	{
		static USoundAttenuation* Small = nullptr;
		static USoundAttenuation* Large = nullptr;
		USoundAttenuation*& Att = bLarge ? Large : Small;
		if (!Att)
		{
			Att = NewObject<USoundAttenuation>(GetTransientPackage());
			Att->AddToRoot();
			Att->Attenuation.bAttenuate = true;
			Att->Attenuation.bSpatialize = true;
			Att->Attenuation.AttenuationShapeExtents = FVector(bLarge ? 600.f : 300.f, 0.f, 0.f);
			Att->Attenuation.FalloffDistance = bLarge ? 4500.f : 2500.f;
		}
		return Att;
	}

	UWorld* AuGetWorld(const UObject* WorldContext)
	{
		return (GEngine && WorldContext) ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	}
}

// ---------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------

void LivreurAudio::SetVolumes(float Music, float Sfx)
{
	GAuMusicVolume = FMath::Clamp(Music, 0.f, 1.f);
	GAuSfxVolume = FMath::Clamp(Sfx, 0.f, 1.f);
}

float LivreurAudio::GetMusicVolume() { return GAuMusicVolume; }
float LivreurAudio::GetSfxVolume() { return GAuSfxVolume; }

const TArray<int16>& LivreurAudio::GetMusic(int32 Track)
{
	static TArray<int16> Game;
	static TArray<int16> Menu;
	if (Track == 1)
	{
		if (Menu.Num() == 0) { Menu = AuMakeMenuMusic(); }
		return Menu;
	}
	if (Game.Num() == 0) { Game = AuMakeGameMusic(); }
	return Game;
}

const TArray<int16>& LivreurAudio::GetEngineLoop()
{
	static TArray<int16> Engine;
	if (Engine.Num() == 0) { Engine = AuMakeEngine(); }
	return Engine;
}

void LivreurAudio::Play(const UObject* WorldContext, ELivreurSound Sound, const FVector& Location, bool b2D, float Volume, float Pitch)
{
	UWorld* World = AuGetWorld(WorldContext);
	if (!World || World->GetNetMode() == NM_DedicatedServer || GAuSfxVolume <= 0.001f)
	{
		return;
	}
	if (!b2D)
	{
		// Optimisation : un son 3D hors de portée d'écoute (3 000 cm) n'est même pas créé
		const APlayerController* PC = World->GetFirstPlayerController();
		if (PC && PC->PlayerCameraManager
			&& FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(), Location) > FMath::Square(3000.f))
		{
			return;
		}
	}
	const TArray<int16>& Pcm = AuGetSfx(Sound);
	if (Pcm.Num() == 0)
	{
		return;
	}
	USoundWaveProcedural* Wave = AuMakeWave();
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * sizeof(int16));

	const float Vol = Volume * GAuSfxVolume;
	UAudioComponent* AC = b2D
		? UGameplayStatics::SpawnSound2D(World, Wave, Vol, Pitch, 0.f, nullptr, false, true)
		: UGameplayStatics::SpawnSoundAtLocation(World, Wave, Location, FRotator::ZeroRotator, Vol, Pitch, 0.f, AuGetAttenuation(false), nullptr, true);
	if (!AC)
	{
		return;
	}
	// Un son procédural ne s'arrête pas tout seul : on le coupe à la fin de l'échantillon.
	const float Duration = Pcm.Num() / (float)SampleRate / FMath::Max(0.1f, Pitch) + 0.1f;
	TWeakObjectPtr<UAudioComponent> Weak(AC);
	FTimerHandle Handle;
	World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak]()
	{
		if (UAudioComponent* C = Weak.Get())
		{
			C->Stop();
		}
	}), Duration, false);
}

void LivreurAudio::PlayAll(const UObject* WorldContext, ELivreurSound Sound, const FVector& Location, bool b2D)
{
	UWorld* World = AuGetWorld(WorldContext);
	if (!World)
	{
		return;
	}
	if (World->GetNetMode() != NM_Client)
	{
		if (ALivreurGameState* GS = World->GetGameState<ALivreurGameState>())
		{
			GS->MulticastSound(Sound, Location, b2D);
			return;
		}
	}
	Play(World, Sound, Location, b2D);
}

void LivreurAudio::PlayUI(ELivreurSound Sound)
{
	if (GEngine && GEngine->GameViewport)
	{
		if (UWorld* World = GEngine->GameViewport->GetWorld())
		{
			Play(World, Sound, FVector::ZeroVector, true, 0.8f);
		}
	}
}

// ---------------------------------------------------------------------------
// Lecture en boucle
// ---------------------------------------------------------------------------

ULivreurLoopSound::ULivreurLoopSound()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}

void ULivreurLoopSound::Start(const TArray<int16>* InBuffer, bool bInMusic, bool b2D, float InVolume)
{
	Stop();
	AActor* Owner = GetOwner();
	if (!Owner || !InBuffer || InBuffer->Num() == 0 || !GetWorld() || GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	Buffer = InBuffer;
	bMusic = bInMusic;
	BaseVolume = InVolume;
	ReadPos = 0;
	AppliedVolume = -1.f;

	Wave = AuMakeWave();
	Audio = NewObject<UAudioComponent>(Owner);
	Audio->bAutoActivate = false;
	Audio->bAutoDestroy = false;
	Audio->bAllowSpatialization = !b2D;
	Audio->bIsUISound = b2D;
	if (!b2D)
	{
		Audio->AttenuationSettings = AuGetAttenuation(true);
	}
	if (USceneComponent* Root = Owner->GetRootComponent())
	{
		Audio->SetupAttachment(Root);
	}
	Audio->SetSound(Wave);
	Audio->RegisterComponent();
	Feed();
	Audio->SetVolumeMultiplier(FMath::Max(0.0001f, BaseVolume * (bMusic ? GAuMusicVolume : GAuSfxVolume)));
	Audio->Play();
}

void ULivreurLoopSound::Stop()
{
	if (Audio)
	{
		Audio->Stop();
		Audio->DestroyComponent();
	}
	Audio = nullptr;
	Wave = nullptr;
	Buffer = nullptr;
}

void ULivreurLoopSound::SetPitch(float InPitch)
{
	if (Audio)
	{
		Audio->SetPitchMultiplier(FMath::Clamp(InPitch, 0.3f, 3.f));
	}
}

void ULivreurLoopSound::Feed()
{
	if (!Wave || !Buffer || Buffer->Num() == 0)
	{
		return;
	}
	// On garde toujours environ une seconde d'avance dans la file du son procédural.
	const int32 TargetBytes = LivreurAudio::SampleRate * (int32)sizeof(int16);
	const int32 Chunk = LivreurAudio::SampleRate / 4;
	for (int32 Guard = 0; Guard < 16 && Wave->GetAvailableAudioByteCount() < TargetBytes; ++Guard)
	{
		const int32 Count = FMath::Min(Chunk, Buffer->Num() - ReadPos);
		Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer->GetData() + ReadPos), Count * sizeof(int16));
		ReadPos = (ReadPos + Count) % Buffer->Num();
	}
}

void ULivreurLoopSound::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Audio)
	{
		return;
	}
	Feed();
	const float Volume = FMath::Max(0.0001f, BaseVolume * (bMusic ? GAuMusicVolume : GAuSfxVolume));
	if (!FMath::IsNearlyEqual(Volume, AppliedVolume, 0.005f))
	{
		AppliedVolume = Volume;
		Audio->SetVolumeMultiplier(Volume);
	}
}

void ULivreurLoopSound::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Stop();
	Super::EndPlay(EndPlayReason);
}
