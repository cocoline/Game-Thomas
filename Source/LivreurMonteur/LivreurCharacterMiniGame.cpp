#include "LivreurCharacter.h"
#include "LivreurInteractable.h"
#include "LivreurAudio.h"
#include "LivreurGameState.h"
#include "LivreurData.h"
#include "CarryableActor.h"
#include "DeliveryTruck.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

// ---------------------------------------------------------------------------
// Mini-jeux de montage
// Chaque étape de montage se joue avec un petit exercice qui dépend de l'outil en main :
//  - Mains      : Equilibre  (maintenir / relâcher le clic pour garder la pièce dans la zone)
//  - Tournevis  : Vissage    (tourner la souris ou le stick droit en cercles)
//  - Clé Allen  : Séquence   (enchaîner les directions affichées avec ZQSD / stick gauche)
//  - Cutter     : Séquence   (découpe en suivant le tracé)
//  - Marteau    : Frappe     (cliquer quand l'aiguille passe dans la zone verte)
// Le mini-jeu tourne chez le joueur local ; à la fin, ServerUse valide l'étape comme avant
// (un mauvais outil reste une erreur comptée par le serveur).
// ---------------------------------------------------------------------------

namespace
{
	/** Direction dominante d'une entrée de déplacement : 0 haut, 1 droite, 2 bas, 3 gauche, -1 neutre. */
	int32 MgDirection(const FVector2D& V)
	{
		if (V.Size() < 0.6f)
		{
			return -1;
		}
		if (FMath::Abs(V.Y) >= FMath::Abs(V.X))
		{
			return V.Y > 0.f ? 0 : 2;
		}
		return V.X > 0.f ? 1 : 3;
	}

	ELivreurSound MgToolSound(ELivreurTool Tool)
	{
		switch (Tool)
		{
		case ELivreurTool::Cutter:    return ELivreurSound::Cutter;
		case ELivreurTool::Tournevis: return ELivreurSound::Screw;
		case ELivreurTool::CleAllen:  return ELivreurSound::Allen;
		case ELivreurTool::Marteau:   return ELivreurSound::Hammer;
		default:                      return ELivreurSound::Hands;
		}
	}
}

void ALivreurCharacter::StartMiniGame(AActor* Target, const FString& StepText)
{
	if (!Target || Carried || Seat.Truck)
	{
		return;
	}
	// Les outils améliorés rendent les exercices plus courts et plus tolérants.
	const float Factor = FMath::Clamp(GetToolTimeFactor(), 0.4f, 1.f);
	FRandomStream Rand(FPlatformTime::Cycles());

	Mini = FLivreurMiniGameState();
	Mini.Target = Target;
	Mini.StepText = StepText;
	switch (CurrentTool)
	{
	case ELivreurTool::Mains:
		Mini.Kind = ELivreurMiniGame::Equilibre;
		Mini.Cursor = 0.2f;
		Mini.ZoneHalf = 0.11f / FMath::Sqrt(Factor);
		Mini.Needed = 2.2f * Factor; // secondes passées dans la zone
		Mini.Speed = Rand.FRandRange(0.f, 6.f); // phase du mouvement de la zone
		break;
	case ELivreurTool::Tournevis:
		Mini.Kind = ELivreurMiniGame::Vissage;
		Mini.Needed = 2.f * PI * FMath::Max(1.f, 2.5f * Factor); // 2,5 tours (moins avec de meilleurs outils)
		break;
	case ELivreurTool::Marteau:
		Mini.Kind = ELivreurMiniGame::Frappe;
		Mini.HitsNeeded = Factor < 0.7f ? 2 : 3;
		Mini.ZoneHalf = 0.085f / FMath::Sqrt(Factor);
		Mini.ZoneCenter = Rand.FRandRange(0.2f, 0.8f);
		Mini.Speed = 3.2f;
		break;
	default: // Clé Allen, cutter
	{
		Mini.Kind = ELivreurMiniGame::Sequence;
		const int32 Len = FMath::Clamp(FMath::RoundToInt(5.f * Factor), 3, 5);
		for (int32 i = 0; i < Len; ++i)
		{
			uint8 Dir = (uint8)Rand.RandRange(0, 3);
			if (i > 0 && Dir == Mini.Sequence[i - 1]) { Dir = (uint8)((Dir + 1 + Rand.RandRange(0, 2)) % 4); }
			Mini.Sequence.Add(Dir);
		}
		break;
	}
	}
	bUseHeld = false;
	UseElapsed = 0.f;
	// Le joueur s'arrête pendant l'exercice
	GetCharacterMovement()->StopMovementImmediately();
	LivreurAudio::Play(this, ELivreurSound::Click, GetActorLocation(), true, 0.5f);
}

void ALivreurCharacter::EndMiniGame(bool bSuccess)
{
	AActor* Target = Mini.Target.Get();
	if (bSuccess && Target)
	{
		ServerUse(Target, CurrentTool);
		LivreurAudio::Play(this, MgToolSound(CurrentTool), Target->GetActorLocation(), false, 0.9f, 1.1f);
	}
	Mini = FLivreurMiniGameState();
}

void ALivreurCharacter::UpdateMiniGame(float DeltaSeconds)
{
	if (!IsInMiniGame())
	{
		return;
	}
	// L'exercice s'arrête si la cible disparaît, si l'étape n'est plus faisable ou si on s'éloigne.
	AActor* Target = Mini.Target.Get();
	ILivreurInteractable* I = Cast<ILivreurInteractable>(Target);
	FText Text;
	float Duration = 0.f;
	if (!Target || !I || Carried || Seat.Truck || !I->GetUseInfo(this, CurrentTool, Text, Duration)
		|| FVector::Dist(Target->GetActorLocation(), GetActorLocation()) > InteractRange + 250.f)
	{
		EndMiniGame(false);
		return;
	}
	if (Text.ToString() != Mini.StepText)
	{
		// Un coéquipier a fait l'étape entre-temps : on repart sur la nouvelle.
		EndMiniGame(false);
		return;
	}

	Mini.Time += DeltaSeconds;
	Mini.SoundTimer -= DeltaSeconds;
	switch (Mini.Kind)
	{
	case ELivreurMiniGame::Equilibre:
	{
		// La zone dérive doucement ; la pièce monte tant qu'on maintient le clic et retombe sinon.
		const float T = Mini.Time + Mini.Speed;
		Mini.ZoneCenter = 0.5f + 0.28f * FMath::Sin(T * 0.85f) + 0.1f * FMath::Sin(T * 2.1f + 1.3f);
		Mini.ZoneCenter = FMath::Clamp(Mini.ZoneCenter, Mini.ZoneHalf, 1.f - Mini.ZoneHalf);
		Mini.CursorVel += (Mini.bHold ? 2.4f : -2.1f) * DeltaSeconds;
		Mini.CursorVel *= FMath::Max(0.f, 1.f - 1.6f * DeltaSeconds);
		Mini.Cursor += Mini.CursorVel * DeltaSeconds;
		if (Mini.Cursor < 0.f) { Mini.Cursor = 0.f; Mini.CursorVel = 0.f; }
		if (Mini.Cursor > 1.f) { Mini.Cursor = 1.f; Mini.CursorVel = 0.f; }
		const bool bIn = FMath::Abs(Mini.Cursor - Mini.ZoneCenter) <= Mini.ZoneHalf;
		const float Rate = 1.f / FMath::Max(0.5f, Mini.Needed);
		Mini.Progress = FMath::Clamp(Mini.Progress + (bIn ? Rate : -Rate * 0.35f) * DeltaSeconds, 0.f, 1.f);
		if (bIn && Mini.SoundTimer <= 0.f)
		{
			Mini.SoundTimer = 0.45f;
			LivreurAudio::Play(this, MgToolSound(CurrentTool), Target->GetActorLocation(), false, 0.45f, FMath::FRandRange(0.95f, 1.1f));
		}
		break;
	}
	case ELivreurMiniGame::Vissage:
		Mini.Progress = FMath::Clamp(FMath::Abs(Mini.Accum) / Mini.Needed, 0.f, 1.f);
		break;
	case ELivreurMiniGame::Frappe:
		// L'aiguille fait des allers-retours, de plus en plus vite à chaque coup réussi.
		Mini.Cursor = 0.5f + 0.5f * FMath::Sin(Mini.Time * (Mini.Speed + Mini.Hits * 0.7f));
		Mini.Progress = (float)Mini.Hits / FMath::Max(1, Mini.HitsNeeded);
		break;
	case ELivreurMiniGame::Sequence:
		Mini.Progress = Mini.Sequence.Num() > 0 ? (float)Mini.SeqIndex / Mini.Sequence.Num() : 1.f;
		break;
	default:
		break;
	}

	if (Mini.Progress >= 1.f)
	{
		EndMiniGame(true);
	}
}

void ALivreurCharacter::MiniGameClick()
{
	switch (Mini.Kind)
	{
	case ELivreurMiniGame::Equilibre:
		Mini.bHold = true;
		break;
	case ELivreurMiniGame::Frappe:
	{
		const FVector Loc = Mini.Target.IsValid() ? Mini.Target->GetActorLocation() : GetActorLocation();
		if (FMath::Abs(Mini.Cursor - Mini.ZoneCenter) <= Mini.ZoneHalf)
		{
			++Mini.Hits;
			Mini.GoodAt = Mini.Time;
			Mini.ZoneCenter = FMath::FRandRange(0.15f, 0.85f);
			LivreurAudio::Play(this, ELivreurSound::Hammer, Loc, false, 0.9f, FMath::FRandRange(0.95f, 1.08f));
		}
		else
		{
			Mini.ErrorAt = Mini.Time;
			LivreurAudio::Play(this, ELivreurSound::StepWrong, Loc, true, 0.4f, 1.3f);
		}
		break;
	}
	default:
		break;
	}
}

void ALivreurCharacter::MiniGameMove(const FVector2D& V)
{
	if (Mini.Kind != ELivreurMiniGame::Sequence)
	{
		return;
	}
	const int32 Dir = MgDirection(V);
	if (Dir < 0)
	{
		Mini.bMoveLatched = false;
		return;
	}
	if (Mini.bMoveLatched || !Mini.Sequence.IsValidIndex(Mini.SeqIndex))
	{
		return;
	}
	Mini.bMoveLatched = true;
	const FVector Loc = Mini.Target.IsValid() ? Mini.Target->GetActorLocation() : GetActorLocation();
	if (Dir == Mini.Sequence[Mini.SeqIndex])
	{
		++Mini.SeqIndex;
		Mini.GoodAt = Mini.Time;
		LivreurAudio::Play(this, MgToolSound(CurrentTool), Loc, false, 0.6f, 0.9f + 0.06f * Mini.SeqIndex);
	}
	else
	{
		// Erreur : on reprend la série depuis le début
		Mini.SeqIndex = 0;
		Mini.ErrorAt = Mini.Time;
		LivreurAudio::Play(this, ELivreurSound::StepWrong, Loc, true, 0.4f, 1.3f);
	}
}

void ALivreurCharacter::MiniGameRotate(const FVector2D& V)
{
	if (Mini.Kind != ELivreurMiniGame::Vissage || V.SizeSquared() < 1e-6f)
	{
		return;
	}
	// On cumule la rotation de la direction (mouvement circulaire de la souris, ou stick qui tourne).
	const float Angle = FMath::Atan2((float)V.Y, (float)V.X);
	if (Mini.bHasAngle)
	{
		float Delta = FMath::FindDeltaAngleRadians(Mini.LastAngle, Angle);
		// Les à-coups (changement de direction brusque) ne comptent presque pas
		Delta = FMath::Clamp(Delta, -0.6f, 0.6f);
		Mini.Accum += Delta;
		if (Mini.SoundTimer <= 0.f && FMath::Abs(Delta) > 0.02f)
		{
			Mini.SoundTimer = 0.4f;
			const FVector Loc = Mini.Target.IsValid() ? Mini.Target->GetActorLocation() : GetActorLocation();
			LivreurAudio::Play(this, MgToolSound(CurrentTool), Loc, false, 0.55f, FMath::FRandRange(0.95f, 1.08f));
		}
	}
	Mini.LastAngle = Angle;
	Mini.bHasAngle = true;
}
