#include "LivreurHUD.h"
#include "LivreurCharacter.h"
#include "LivreurGameState.h"
#include "LivreurPlayerState.h"
#include "LivreurPlayerController.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "CartonActor.h"
#include "FurnitureActor.h"
#include "PlacementMarker.h"
#include "ClientHouse.h"
#include "DeliveryTruck.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "LivreurGPS.h"

namespace
{
	const FLinearColor HudOrange(1.f, 0.55f, 0.08f);
	const FLinearColor HudSoft(0.85f, 0.88f, 0.95f);
	const FLinearColor HudGood(0.4f, 1.f, 0.5f);
	const FLinearColor HudBad(1.f, 0.35f, 0.3f);

	/** Flèche pleine (triangle + tige) pointant vers Dir : 0 haut, 1 droite, 2 bas, 3 gauche. */
	void HudDrawArrow(UCanvas* Canvas, const FVector2D& C, float S, int32 Dir, const FLinearColor& Color)
	{
		if (!Canvas)
		{
			return;
		}
		const float Ang = FMath::DegreesToRadians(-90.f + 90.f * Dir);
		const FVector2D F(FMath::Cos(Ang), FMath::Sin(Ang));
		const FVector2D Rt(-F.Y, F.X);
		auto Tri = [&Color](const FVector2D& A, const FVector2D& B, const FVector2D& D)
		{
			FCanvasUVTri T;
			T.V0_Pos = A; T.V1_Pos = B; T.V2_Pos = D;
			T.V0_Color = Color; T.V1_Color = Color; T.V2_Color = Color;
			return T;
		};
		TArray<FCanvasUVTri> Tris;
		// Pointe
		Tris.Add(Tri(C + F * S, C + Rt * S * 0.8f, C - Rt * S * 0.8f));
		// Tige
		const FVector2D A = C + Rt * S * 0.32f, B = C - Rt * S * 0.32f;
		const FVector2D A2 = A - F * S * 0.9f, B2 = B - F * S * 0.9f;
		Tris.Add(Tri(A, B, B2));
		Tris.Add(Tri(A, B2, A2));
		Canvas->K2_DrawTriangle(nullptr, Tris);
	}

	/**
	 * Dessine une étoile à 5 branches pleine (éventail de 10 triangles).
	 * Fill : 1 = étoile entière, 0.5 = moitié gauche seulement.
	 */
	void HudDrawStar(UCanvas* Canvas, const FVector2D& C, float R, const FLinearColor& Color, float Fill = 1.f)
	{
		if (!Canvas || R <= 0.f)
		{
			return;
		}
		FVector2D Pts[11];
		for (int32 i = 0; i <= 10; ++i)
		{
			const float Ang = FMath::DegreesToRadians(-90.f + 36.f * i);
			const float Rad = (i % 2 == 0) ? R : R * 0.42f;
			Pts[i] = C + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * Rad;
		}
		TArray<FCanvasUVTri> Tris;
		const int32 First = Fill >= 0.99f ? 0 : 5; // triangles 5..9 = moitié gauche
		for (int32 i = First; i < 10; ++i)
		{
			FCanvasUVTri T;
			T.V0_Pos = C;
			T.V1_Pos = Pts[i];
			T.V2_Pos = Pts[i + 1];
			T.V0_Color = Color;
			T.V1_Color = Color;
			T.V2_Color = Color;
			Tris.Add(T);
		}
		Canvas->K2_DrawTriangle(nullptr, Tris);
	}
}

void ALivreurHUD::BeginPlay()
{
	Super::BeginPlay();
	StartTime = GetWorld()->GetTimeSeconds();
}

void ALivreurHUD::AddNotification(const FString& InText, const FLinearColor& Color)
{
	FLivreurNotification N;
	N.Text = InText;
	N.Color = Color;
	N.Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	Notifications.Add(N);
	if (Notifications.Num() > 8)
	{
		Notifications.RemoveAt(0);
	}
}

namespace
{
	// Taille de base (points, à 1080p) et graisse de chaque rôle : petit, moyen, grand.
	const int32 HudRolePt[] = { 13, 16, 23 };
	const bool HudRoleBold[] = { false, false, true };

	UFont* HudMakeFont(const UFont* Base, int32 Pt, bool bBold)
	{
		UFont* F = NewObject<UFont>(GetTransientPackage(), NAME_None, RF_Transient);
		F->FontCacheType = EFontCacheType::Runtime;
		if (const FCompositeFont* Composite = Base->GetCompositeFont())
		{
			F->CompositeFont = *Composite;
		}
		F->LegacyFontSize = Pt;
		F->LegacyFontName = bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular"));
		return F;
	}

	const UFont* HudBaseFont()
	{
		static TWeakObjectPtr<UFont> Cached;
		if (!Cached.IsValid())
		{
			UFont* Roboto = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
			if (Roboto && Roboto->FontCacheType == EFontCacheType::Runtime && Roboto->GetCompositeFont())
			{
				Cached = Roboto;
			}
		}
		return Cached.Get();
	}
}

UFont* ALivreurHUD::GetRoleFont(int32 FontRole)
{
	FontRole = FMath::Clamp(FontRole, 0, 2);
	if (!bFontsInitialized)
	{
		bFontsInitialized = true;
		RoleFonts.Reset();
		if (const UFont* Base = HudBaseFont())
		{
			for (int32 i = 0; i < 3; ++i)
			{
				RoleFonts.Add(HudMakeFont(Base, HudRolePt[i], HudRoleBold[i]));
			}
		}
	}
	if (RoleFonts.IsValidIndex(FontRole) && RoleFonts[FontRole])
	{
		return RoleFonts[FontRole];
	}
	// Repli : polices du moteur
	return FontRole == 0 ? GEngine->GetSmallFont() : (FontRole == 1 ? GEngine->GetMediumFont() : GEngine->GetLargeFont());
}

UFont* ALivreurHUD::ResolveFont(UFont* Font, float& InOutScale)
{
	const int32 FontRole = RoleFonts.IndexOfByKey(Font);
	const UFont* Base = HudBaseFont();
	if (FontRole == INDEX_NONE || !Base)
	{
		return Font;
	}
	const float WantedPt = HudRolePt[FontRole] * InOutScale;
	const int32 Pt = FMath::Clamp(FMath::RoundToInt(WantedPt), 6, 120);
	const int32 Key = Pt * 2 + (HudRoleBold[FontRole] ? 1 : 0);
	TObjectPtr<UFont>* Found = SizedFonts.Find(Key);
	UFont* Sized = Found ? Found->Get() : nullptr;
	if (!Sized)
	{
		Sized = HudMakeFont(Base, Pt, HudRoleBold[FontRole]);
		SizedFonts.Add(Key, Sized);
	}
	InOutScale = WantedPt / (float)Pt;
	return Sized;
}

void ALivreurHUD::MeasureText(const FString& Str, float& OutW, float& OutH, UFont* Font, float Scale)
{
	OutW = OutH = 0.f;
	if (Str.IsEmpty() || !Canvas)
	{
		return;
	}
	float S = Scale * UI;
	UFont* F = ResolveFont(Font, S);
	GetTextSize(Str, OutW, OutH, F, S);
}

void ALivreurHUD::Text(const FString& Str, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale, bool bCenter)
{
	if (Str.IsEmpty() || !Canvas)
	{
		return;
	}
	float S = Scale * UI;
	UFont* F = ResolveFont(Font, S);
	if (bCenter)
	{
		float W = 0.f, H = 0.f;
		GetTextSize(Str, W, H, F, S);
		X -= W * 0.5f;
	}
	const float Off = FMath::Max(1.f, 2.f * UI);
	DrawText(Str, FLinearColor(0.f, 0.f, 0.f, 0.85f * Color.A), X + Off, Y + Off, F, S);
	DrawText(Str, Color, X, Y, F, S);
}

void ALivreurHUD::Panel(float X, float Y, float W, float H, const FLinearColor& Color)
{
	DrawRect(Color, X, Y, W, H);
}

void ALivreurHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	UI = FMath::Max(0.6f, Canvas->ClipY / 1080.f);

	ALivreurCharacter* Char = Cast<ALivreurCharacter>(GetOwningPawn());
	ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(PlayerOwner);
	if (PC && PC->IsPauseMenuOpen())
	{
		return;
	}

	DrawStatus(GS);
	DrawContract(GS);
	DrawCompass(GS, Char);
	DrawGPS(GS, Char);
	DrawNotifications();
	if (Char)
	{
		DrawCrosshairAndPrompts(Char);
		if (Char->GetSeatedTruck())
		{
			DrawDriving(Char);
		}
		else
		{
			DrawToolbar(Char);
		}
	}
	DrawSummary(GS);
	if (PC && PC->IsHelpVisible())
	{
		DrawHelp();
	}
}

void ALivreurHUD::DrawCrosshairAndPrompts(ALivreurCharacter* Char)
{
	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;
	if (!Char->GetSeatedTruck())
	{
		const bool bFocus = !Char->GetInteractPrompt().IsEmpty() || !Char->GetUsePrompt().IsEmpty();
		const float R = (bFocus ? 5.f : 3.f) * UI;
		DrawRect(bFocus ? HudOrange : FLinearColor(1.f, 1.f, 1.f, 0.8f), CX - R, CY - R, R * 2.f, R * 2.f);
	}

	if (Char->IsInMiniGame())
	{
		DrawMiniGame(Char);
		return;
	}

	UFont* Medium = HudMedium();
	const ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(GetOwningPlayerController());
	auto Adapt = [PC](const FText& T) { return PC ? PC->AdaptPrompt(T.ToString()) : T.ToString(); };
	float Y = CY + 60.f * UI;
	if (!Char->GetInfoPrompt().IsEmpty())
	{
		Text(Adapt(Char->GetInfoPrompt()), CX, Y, HudSoft, Medium, 1.f, true);
		Y += 30.f * UI;
	}
	if (!Char->GetInteractPrompt().IsEmpty())
	{
		Text(Adapt(Char->GetInteractPrompt()), CX, Y, FLinearColor::White, Medium, 1.2f, true);
		Y += 34.f * UI;
	}
	if (!Char->GetUsePrompt().IsEmpty())
	{
		Text(Adapt(Char->GetUsePrompt()), CX, Y, HudOrange, Medium, 1.1f, true);
		Y += 34.f * UI;
	}
	const float Progress = Char->GetHoldProgress();
	if (Progress > 0.f)
	{
		const float W = 320.f * UI, H = 14.f * UI;
		Panel(CX - W * 0.5f, Y, W, H, FLinearColor(0.f, 0.f, 0.f, 0.6f));
		DrawRect(HudOrange, CX - W * 0.5f + 2.f, Y + 2.f, (W - 4.f) * Progress, H - 4.f);
	}
}

void ALivreurHUD::DrawMiniGame(ALivreurCharacter* Char)
{
	const FLivreurMiniGameState& M = Char->GetMiniGame();
	const ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(GetOwningPlayerController());
	const bool bPad = PC && PC->IsUsingGamepad();
	UFont* Small = HudSmall();
	UFont* Medium = HudMedium();
	const FLinearColor Green(0.3f, 0.95f, 0.4f);
	const FLinearColor Track(0.12f, 0.13f, 0.16f, 1.f);

	const float W = 560.f * UI;
	const float H = 200.f * UI;
	const float CX = Canvas->ClipX * 0.5f;
	const float X = CX - W * 0.5f;
	const float Y = Canvas->ClipY * 0.5f + 50.f * UI;
	const bool bError = M.Time - M.ErrorAt < 0.3f;
	const bool bGood = M.Time - M.GoodAt < 0.2f;
	Panel(X, Y, W, H, FLinearColor(0.02f, 0.02f, 0.05f, 0.82f));
	DrawRect(bError ? HudBad : (bGood ? Green : HudOrange), X, Y, W, 4.f * UI);

	FString Title, Help;
	switch (M.Kind)
	{
	case ELivreurMiniGame::Equilibre:
		Title = TEXT("AJUSTER LA PIÈCE");
		Help = bPad ? TEXT("Maintenez RT pour pousser, relâchez pour revenir : restez dans la zone verte")
			: TEXT("Maintenez le clic gauche pour pousser, relâchez pour revenir : restez dans la zone verte");
		break;
	case ELivreurMiniGame::Vissage:
		Title = TEXT("VISSER");
		Help = bPad ? TEXT("Faites tourner le stick droit en cercles") : TEXT("Faites des cercles avec la souris");
		break;
	case ELivreurMiniGame::Sequence:
		Title = Char->GetTool() == ELivreurTool::Cutter ? TEXT("DÉCOUPER") : TEXT("SERRER EN CROIX");
		Help = bPad ? TEXT("Reproduisez les directions avec le stick gauche") : TEXT("Reproduisez les directions avec Z Q S D (ou les flèches)");
		break;
	case ELivreurMiniGame::Frappe:
		Title = TEXT("FRAPPER");
		Help = bPad ? TEXT("Appuyez sur RT quand l'aiguille est dans la zone verte") : TEXT("Cliquez quand l'aiguille est dans la zone verte");
		break;
	default:
		break;
	}
	Text(FString::Printf(TEXT("%s — %s"), *Title, *M.StepText), CX, Y + 12.f * UI, HudOrange, Medium, 1.f, true);
	Text(Help, CX, Y + 40.f * UI, HudSoft, Small, 1.f, true);

	const float GX = X + 40.f * UI;
	const float GW = W - 80.f * UI;
	const float GY = Y + 78.f * UI;
	switch (M.Kind)
	{
	case ELivreurMiniGame::Equilibre:
	case ELivreurMiniGame::Frappe:
	{
		const float BarH = 34.f * UI;
		DrawRect(Track, GX, GY, GW, BarH);
		const float ZoneX = GX + (M.ZoneCenter - M.ZoneHalf) * GW;
		DrawRect(FLinearColor(Green.R, Green.G, Green.B, 0.75f), ZoneX, GY, M.ZoneHalf * 2.f * GW, BarH);
		const float CursorX = GX + M.Cursor * GW;
		if (M.Kind == ELivreurMiniGame::Equilibre)
		{
			// La pièce : un bloc couleur bois
			DrawRect(FLinearColor(0.85f, 0.6f, 0.32f), CursorX - 9.f * UI, GY - 6.f * UI, 18.f * UI, BarH + 12.f * UI);
		}
		else
		{
			DrawRect(FLinearColor::White, CursorX - 2.f * UI, GY - 8.f * UI, 4.f * UI, BarH + 16.f * UI);
			for (int32 i = 0; i < M.HitsNeeded; ++i)
			{
				const float S = 16.f * UI;
				const float SX = CX - (M.HitsNeeded * (S + 8.f * UI)) * 0.5f + i * (S + 8.f * UI);
				DrawRect(i < M.Hits ? Green : Track, SX, GY + BarH + 14.f * UI, S, S);
			}
		}
		break;
	}
	case ELivreurMiniGame::Vissage:
	{
		// Tête de vis qui tourne avec le mouvement, entourée d'un anneau de progression
		const FVector2D C(CX, GY + 36.f * UI);
		const float R = 36.f * UI;
		const int32 Dots = 24;
		for (int32 i = 0; i < Dots; ++i)
		{
			const float A = 2.f * PI * i / Dots - PI * 0.5f;
			const bool bLit = (float)i / Dots < M.Progress;
			const FVector2D P = C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (R + 14.f * UI);
			DrawRect(bLit ? Green : Track, P.X - 4.f * UI, P.Y - 4.f * UI, 8.f * UI, 8.f * UI);
		}
		const float Spin = M.Accum;
		const FVector2D D1(FMath::Cos(Spin), FMath::Sin(Spin));
		const FVector2D D2(-D1.Y, D1.X);
		DrawRect(FLinearColor(0.7f, 0.72f, 0.78f), C.X - R * 0.7f, C.Y - R * 0.7f, R * 1.4f, R * 1.4f);
		Canvas->K2_DrawLine(C - D1 * R * 0.6f, C + D1 * R * 0.6f, 6.f * UI, FLinearColor(0.15f, 0.15f, 0.18f));
		Canvas->K2_DrawLine(C - D2 * R * 0.6f, C + D2 * R * 0.6f, 6.f * UI, FLinearColor(0.15f, 0.15f, 0.18f));
		break;
	}
	case ELivreurMiniGame::Sequence:
	{
		const int32 N = M.Sequence.Num();
		const float Step = 70.f * UI;
		const float StartX = CX - Step * (N - 1) * 0.5f;
		for (int32 i = 0; i < N; ++i)
		{
			FLinearColor Col = FLinearColor(0.35f, 0.36f, 0.42f);
			if (i < M.SeqIndex) { Col = Green; }
			else if (i == M.SeqIndex) { Col = bError ? HudBad : HudOrange * (0.8f + 0.2f * FMath::Sin(M.Time * 10.f)); }
			const FVector2D C(StartX + Step * i, GY + 30.f * UI);
			DrawRect(Track, C.X - 28.f * UI, C.Y - 28.f * UI, 56.f * UI, 56.f * UI);
			HudDrawArrow(Canvas, C, 20.f * UI, M.Sequence[i], Col);
		}
		break;
	}
	default:
		break;
	}

	// Progression et sortie
	const float PY = Y + H - 44.f * UI;
	DrawRect(Track, GX, PY, GW, 10.f * UI);
	DrawRect(HudOrange, GX, PY, GW * FMath::Clamp(M.Progress, 0.f, 1.f), 10.f * UI);
	Text(bPad ? TEXT("X : abandonner") : TEXT("E : abandonner"), CX, PY + 16.f * UI, HudSoft, Small, 0.9f, true);
}

void ALivreurHUD::DrawToolbar(ALivreurCharacter* Char)
{
	const int32 N = (int32)ELivreurTool::Count;
	const ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(GetOwningPlayerController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const float SlotW = 130.f * UI, SlotH = 54.f * UI, Gap = 8.f * UI;
	const float Total = N * SlotW + (N - 1) * Gap;
	const float X0 = (Canvas->ClipX - Total) * 0.5f;
	const float Y0 = Canvas->ClipY - SlotH - 30.f * UI;
	UFont* Small = HudSmall();
	UFont* Medium = HudMedium();
	for (int32 i = 0; i < N; ++i)
	{
		const bool bSel = (int32)Char->GetTool() == i;
		const float X = X0 + i * (SlotW + Gap);
		Panel(X, Y0, SlotW, SlotH, bSel ? FLinearColor(1.f, 0.5f, 0.05f, 0.85f) : FLinearColor(0.f, 0.f, 0.f, 0.55f));
		if (!bPad)
		{
			Text(FString::FromInt(i + 1), X + 6.f * UI, Y0 + 4.f * UI, FLinearColor(1.f, 1.f, 1.f, 0.7f), Small, 1.f);
		}
		Text(LivreurData::GetToolName((ELivreurTool)i), X + SlotW * 0.5f, Y0 + SlotH * 0.35f, FLinearColor::White, Medium, 0.95f, true);
	}
	Text(bPad ? TEXT("Outils : LB / RB ou croix") : TEXT("Outils : 1-5 ou molette"), Canvas->ClipX * 0.5f, Y0 - 24.f * UI, FLinearColor(1.f, 1.f, 1.f, 0.6f), Small, 1.f, true);
}

void ALivreurHUD::DrawStatus(ALivreurGameState* GS)
{
	if (!GS)
	{
		return;
	}
	UFont* Large = HudLarge();
	UFont* Medium = HudMedium();
	UFont* Small = HudSmall();
	const float X = 24.f * UI, Y = 20.f * UI;
	Panel(X - 10.f * UI, Y - 8.f * UI, 460.f * UI, 172.f * UI);
	Text(TEXT("MEUBL'EXPRESS"), X, Y, HudOrange, Large, 0.9f);
	Text(FString::Printf(TEXT("Caisse : %s"), *LivreurStatics::FormatMoney(GS->Money)), X, Y + 36.f * UI, FLinearColor::White, Medium, 1.f);
	Text(FString::Printf(TEXT("Réputation : %.1f / 5    Jour %d"), GS->Reputation, GS->Day), X, Y + 62.f * UI, HudSoft, Medium, 1.f);

	// Niveau du livreur local + barre d'expérience
	const ALivreurPlayerState* PS = PlayerOwner ? PlayerOwner->GetPlayerState<ALivreurPlayerState>() : nullptr;
	const int32 Level = PS ? PS->Level : 1;
	const int32 Need = LivreurProgress::XPToNext(Level);
	const bool bMax = Level >= LivreurProgress::MaxLevel();
	Text(bMax ? FString::Printf(TEXT("Niveau %d (max)"), Level)
		: FString::Printf(TEXT("Niveau %d — %d / %d XP"), Level, PS ? PS->XP : 0, Need), X, Y + 88.f * UI, FLinearColor(1.f, 0.85f, 0.3f), Medium, 1.f);
	const float BarW = 430.f * UI, BarH = 8.f * UI, BarY = Y + 114.f * UI;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, BarY, BarW, BarH);
	DrawRect(FLinearColor(1.f, 0.8f, 0.2f), X, BarY, BarW * (bMax ? 1.f : FMath::Clamp((PS ? PS->XP : 0) / (float)Need, 0.f, 1.f)), BarH);
	Text(FString::Printf(TEXT("Équipe niv. %d — %d quartier(s) — Difficulté : %s"), GS->TeamLevel,
		GS->UnlockedDistricts, *LivreurProgress::DifficultyName(GS->Difficulty)),
		X, Y + 128.f * UI, HudSoft, Small, 1.f);
}

void ALivreurHUD::DrawContract(ALivreurGameState* GS)
{
	if (!GS)
	{
		return;
	}
	UFont* Medium = HudMedium();
	UFont* Small = HudSmall();
	const float W = 580.f * UI;
	const float X = Canvas->ClipX - W - 20.f * UI;
	float Y = 20.f * UI;

	if (!GS->Active.IsValid())
	{
		Panel(X, Y, W, 64.f * UI);
		Text(TEXT("Aucune commande en cours"), X + 14.f * UI, Y + 8.f * UI, FLinearColor::White, Medium, 1.f);
		Text(TEXT("Choisissez une commande sur le tableau du dépôt."), X + 14.f * UI, Y + 36.f * UI, HudSoft, Small, 1.f);
		return;
	}

	const FLivreurContract& C = GS->Active;
	const FClientDef* Client = LivreurData::GetClient(C.ClientIndex);
	const TArray<FHouseDef>& HouseDefs = LivreurData::GetHouses();

	// Etat de chaque meuble
	TArray<FString> ItemLines;
	TArray<FLinearColor> ItemColors;
	for (int32 Item = 0; Item < C.Items.Num(); ++Item)
	{
		const FFurnitureDef* Def = LivreurData::FindFurniture(C.Items[Item]);
		if (!Def) { continue; }
		FString Status;
		FLinearColor Col = HudSoft;
		AFurnitureActor* Furniture = nullptr;
		for (TActorIterator<AFurnitureActor> It(GetWorld()); It; ++It)
		{
			if (It->ContractId == C.Id && It->GetItemIndex() == Item) { Furniture = *It; break; }
		}
		if (Furniture)
		{
			if (Furniture->GetItemState() == EItemState::Place) { Status = TEXT("installé  [OK]"); Col = HudGood; }
			else if (Furniture->IsAssembled()) { Status = TEXT("monté — à installer"); Col = HudOrange; }
			else if (Furniture->GetCartonsUnpacked() < Furniture->GetCartonsNeeded())
			{
				Status = FString::Printf(TEXT("cartons ouverts %d/%d"), Furniture->GetCartonsUnpacked(), Furniture->GetCartonsNeeded());
			}
			else { Status = FString::Printf(TEXT("montage %d/%d"), Furniture->GetStepsDone(), Furniture->GetNumSteps()); }
		}
		else
		{
			int32 InTruck = 0, Total = 0;
			for (TActorIterator<ACartonActor> It(GetWorld()); It; ++It)
			{
				if (It->ContractId == C.Id && It->GetItemIndex() == Item)
				{
					++Total;
					InTruck += It->GetItemState() == EItemState::DansCamion ? 1 : 0;
				}
			}
			Status = FString::Printf(TEXT("en carton (%d/%d dans le camion)"), InTruck, Total);
		}
		ItemLines.Add(FString::Printf(TEXT("- %s : %s"), *Def->Name, *Status));
		ItemColors.Add(Col);
	}

	const float LineH = 22.f * UI;
	const float H = (150.f * UI) + ItemLines.Num() * LineH;
	Panel(X, Y, W, H);
	float TY = Y + 8.f * UI;
	const float TX = X + 14.f * UI;
	Text(FString::Printf(TEXT("COMMANDE : %s%s"), Client ? *Client->Name : TEXT("?"),
		C.OrderNumber > 1 ? *FString::Printf(TEXT("  (client fidèle, %de commande)"), C.OrderNumber) : TEXT("")), TX, TY, HudOrange, Medium, 1.05f);
	TY += 28.f * UI;
	Text(FString::Printf(TEXT("%s — %s"), Client && Client->Kind == EClientKind::Entreprise ? TEXT("Entreprise") : TEXT("Particulier"),
		HouseDefs.IsValidIndex(C.HouseIndex) ? *HouseDefs[C.HouseIndex].Address : TEXT("")), TX, TY, HudSoft, Small, 1.f);
	TY += LineH;
	Text(FString::Printf(TEXT("Exigences : %s"), *LivreurData::DescribeDemands(C.Demands)), TX, TY, C.Demands ? FLinearColor(1.f, 0.75f, 0.4f) : HudSoft, Small, 1.f);
	TY += LineH;
	const float Elapsed = GS->GetActiveElapsed();
	if (C.TimeLimit <= 0.f)
	{
		Text(FString::Printf(TEXT("Temps : %s (sans limite)"), *LivreurStatics::FormatTime(Elapsed)), TX, TY, FLinearColor::White, Small, 1.f);
	}
	else
	{
		const bool bLate = Elapsed > C.TimeLimit;
		Text(FString::Printf(TEXT("Temps : %s / %s%s"), *LivreurStatics::FormatTime(Elapsed), *LivreurStatics::FormatTime(C.TimeLimit), bLate ? TEXT("  EN RETARD !") : TEXT("")),
			TX, TY, bLate ? HudBad : (Elapsed > C.TimeLimit * 0.75f ? HudOrange : FLinearColor::White), Small, 1.f);
	}
	TY += LineH;
	Text(FString::Printf(TEXT("Paiement prévu : %s"), *LivreurStatics::FormatMoney(C.Reward)), TX, TY, HudSoft, Small, 1.f);
	TY += LineH + 4.f * UI;
	for (int32 i = 0; i < ItemLines.Num(); ++i)
	{
		Text(ItemLines[i], TX, TY, ItemColors[i], Small, 1.f);
		TY += LineH;
	}
}

void ALivreurHUD::DrawCompass(ALivreurGameState* GS, ALivreurCharacter* Char)
{
	if (!GS || !PlayerOwner || !PlayerOwner->PlayerCameraManager)
	{
		return;
	}
	FString Label;
	const FVector Target = GetObjective(GS, Label);

	const FVector CamLoc = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	const float CamYaw = PlayerOwner->PlayerCameraManager->GetCameraRotation().Yaw;
	const FVector ToTarget = Target - CamLoc;
	const float TargetYaw = ToTarget.Rotation().Yaw;
	const float Delta = FRotator::NormalizeAxis(TargetYaw - CamYaw);
	const float Dist = ToTarget.Size2D() / 100.f;

	const float W = 500.f * UI, H = 30.f * UI;
	const float X = (Canvas->ClipX - W) * 0.5f, Y = 18.f * UI;
	Panel(X, Y, W, H);
	// Graduations cardinales
	UFont* Small = HudSmall();
	struct FCard { float Yaw; const TCHAR* Name; };
	const FCard Cards[] = { { 0.f, TEXT("E") }, { 90.f, TEXT("S") }, { 180.f, TEXT("O") }, { -90.f, TEXT("N") } };
	for (const FCard& Card : Cards)
	{
		const float D = FRotator::NormalizeAxis(Card.Yaw - CamYaw);
		if (FMath::Abs(D) < 90.f)
		{
			Text(Card.Name, X + W * 0.5f + D / 90.f * W * 0.5f, Y + 5.f * UI, FLinearColor(1.f, 1.f, 1.f, 0.5f), Small, 1.f, true);
		}
	}
	const float MX = X + W * 0.5f + FMath::Clamp(Delta / 90.f, -1.f, 1.f) * W * 0.5f;
	DrawRect(HudOrange, MX - 6.f * UI, Y, 12.f * UI, H);
	DrawRect(FLinearColor::White, X + W * 0.5f - 1.f, Y + H - 6.f * UI, 2.f, 6.f * UI);
	const FString Arrow = FMath::Abs(Delta) > 90.f ? (Delta > 0.f ? TEXT("  >>") : TEXT("<<  ")) : TEXT("");
	Text(FString::Printf(TEXT("%s%s — %d m%s"), Delta < -90.f ? *Arrow : TEXT(""), *Label, FMath::RoundToInt(Dist), Delta > 90.f ? *Arrow : TEXT("")),
		Canvas->ClipX * 0.5f, Y + H + 6.f * UI, FLinearColor::White, HudMedium(), 0.95f, true);
}

void ALivreurHUD::DrawNotifications()
{
	const float Now = GetWorld()->GetTimeSeconds();
	Notifications.RemoveAll([Now](const FLivreurNotification& N) { return Now - N.Time > 9.f; });
	UFont* Medium = HudMedium();
	const ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(GetOwningPlayerController());
	float Y = Canvas->ClipY - 140.f * UI - Notifications.Num() * 28.f * UI;
	for (const FLivreurNotification& N : Notifications)
	{
		const float Age = Now - N.Time;
		const float Alpha = FMath::Clamp(9.f - Age, 0.f, 1.f);
		FLinearColor Col = N.Color;
		Col.A = Alpha;
		const FString Shown = PC ? PC->AdaptPrompt(N.Text) : N.Text;
		float TW = 0.f, TH = 0.f;
		MeasureText(Shown, TW, TH, Medium, 0.9f);
		Panel(14.f * UI, Y - 3.f * UI, TW + 20.f * UI, 26.f * UI, FLinearColor(0.f, 0.f, 0.f, 0.5f * Alpha));
		Text(Shown, 24.f * UI, Y, Col, Medium, 0.9f);
		Y += 28.f * UI;
	}
}

void ALivreurHUD::DrawSummary(ALivreurGameState* GS)
{
	if (!GS)
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	if (GS->LastSummary.Serial != LastSummarySerial)
	{
		// Un bilan déjà présent à l'arrivée dans la partie n'est pas réaffiché.
		if (LastSummarySerial >= 0 || Now - StartTime > 3.f)
		{
			SummaryShownAt = Now;
		}
		LastSummarySerial = GS->LastSummary.Serial;
	}
	if (Now - SummaryShownAt > 12.f || GS->LastSummary.Serial == 0)
	{
		return;
	}
	const FLivreurSummary& S = GS->LastSummary;
	UFont* Large = HudLarge();
	UFont* Medium = HudMedium();
	const float W = 800.f * UI;
	const float H = (262.f + S.Lines.Num() * 28.f) * UI;
	const float X = (Canvas->ClipX - W) * 0.5f;
	const float Y = Canvas->ClipY * 0.2f;
	Panel(X, Y, W, H, FLinearColor(0.02f, 0.02f, 0.05f, 0.85f));
	DrawRect(HudOrange, X, Y, W, 4.f * UI);
	float TY = Y + 14.f * UI;
	Text(FString::Printf(TEXT("BON DE LIVRAISON SIGNÉ — %s"), *S.ClientName), X + W * 0.5f, TY, HudOrange, Large, 0.8f, true);
	TY += 40.f * UI;

	// Étoiles dessinées : fond gris, remplissage doré, apparition une à une avec un petit rebond
	{
		const float StarR = 22.f * UI;
		const float Gap = 54.f * UI;
		const float RowCY = TY + StarR + 2.f * UI;
		const float StartX = X + W * 0.5f - Gap * 2.f - 60.f * UI;
		const float Age = Now - SummaryShownAt;
		const FLinearColor Gold(1.f, 0.78f, 0.12f);
		const FLinearColor GoldLight(1.f, 0.93f, 0.55f);
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector2D C(StartX + Gap * i, RowCY);
			const float T = FMath::Clamp((Age - 0.25f - 0.18f * i) / 0.35f, 0.f, 1.f);
			const float Pop = T <= 0.f ? 0.f : (T < 1.f ? FMath::Sin(T * PI * 0.5f) * (1.f + 0.25f * FMath::Sin(T * PI)) : 1.f);
			HudDrawStar(Canvas, C + FVector2D(3.f, 3.f) * UI, StarR + 2.f * UI, FLinearColor(0.f, 0.f, 0.f, 0.55f));
			HudDrawStar(Canvas, C, StarR + 2.f * UI, FLinearColor(0.12f, 0.12f, 0.16f, 1.f));
			HudDrawStar(Canvas, C, StarR, FLinearColor(0.32f, 0.32f, 0.38f, 1.f));
			const float Fill = S.Stars >= i + 0.75f ? 1.f : (S.Stars >= i + 0.25f ? 0.5f : 0.f);
			if (Fill > 0.f && Pop > 0.f)
			{
				HudDrawStar(Canvas, C, StarR * Pop, Gold, Fill);
				HudDrawStar(Canvas, C - FVector2D(0.f, 2.f * UI) * Pop, StarR * 0.45f * Pop, GoldLight, Fill);
			}
		}
		const FLinearColor ScoreColor = S.Stars >= 3.5f ? HudGood : (S.Stars >= 2.f ? HudOrange : HudBad);
		Text(FString::Printf(TEXT("%.1f / 5"), S.Stars), StartX + Gap * 4.f + 40.f * UI, RowCY - 14.f * UI, ScoreColor, Large, 0.8f);
		TY += StarR * 2.f + 20.f * UI;
	}
	for (const FString& L : S.Lines)
	{
		Text(L, X + 30.f * UI, TY, HudSoft, Medium, 0.9f);
		TY += 28.f * UI;
	}
	TY += 8.f * UI;
	Text(FString::Printf(TEXT("« %s »"), *S.Quote), X + W * 0.5f, TY, FLinearColor(1.f, 0.6f, 0.85f), Medium, 0.95f, true);
	TY += 34.f * UI;
	Text(FString::Printf(TEXT("Paiement : %s%s   —   Temps : %s"), *LivreurStatics::FormatMoney(S.Pay),
		S.Tip > 0 ? *FString::Printf(TEXT(" + pourboire %s"), *LivreurStatics::FormatMoney(S.Tip)) : TEXT(""), *LivreurStatics::FormatTime(S.Elapsed)),
		X + W * 0.5f, TY, FLinearColor::White, Medium, 1.f, true);
}

void ALivreurHUD::DrawDriving(ALivreurCharacter* Char)
{
	ADeliveryTruck* Truck = Char->GetSeatedTruck();
	if (!Truck)
	{
		return;
	}
	UFont* Large = HudLarge();
	UFont* Small = HudSmall();
	const float X = Canvas->ClipX - 620.f * UI;
	const float Y = Canvas->ClipY - 140.f * UI;
	Panel(X, Y, 240.f * UI, 110.f * UI);
	Text(FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(Truck->GetSpeedKmh())), X + 120.f * UI, Y + 10.f * UI, FLinearColor::White, Large, 1.2f, true);
	Text(FString::Printf(TEXT("Chargement : %d/%d"), Truck->CountCargo(), ADeliveryTruck::NumSlots), X + 120.f * UI, Y + 64.f * UI, HudSoft, Small, 1.f, true);
	Text(Char->IsDriving() ? TEXT("Conducteur") : TEXT("Passager"), X + 120.f * UI, Y + 84.f * UI, HudOrange, Small, 1.f, true);
}

void ALivreurHUD::DrawHelp()
{
	static const TCHAR* KeyboardLines[] = {
		TEXT("COMMANDES  (F1 / H pour masquer)"),
		TEXT("ZQSD / WASD : se déplacer     Maj : courir     Espace : sauter"),
		TEXT("E ou clic gauche : prendre / poser / charger / conduire / parler"),
		TEXT("Clic gauche maintenu sur un carton ou un kit : utiliser l'outil"),
		TEXT("R ou clic droit : pivoter l'objet porté"),
		TEXT("1 Mains  2 Cutter  3 Tournevis  4 Clé Allen  5 Marteau"),
		TEXT("Échap / P : menu"),
	};
	static const TCHAR* GamepadLines[] = {
		TEXT("COMMANDES MANETTE  (Vue pour masquer)"),
		TEXT("Stick G : se déplacer     L3 : courir     A : sauter"),
		TEXT("X ou RT : prendre / poser / charger / conduire / parler"),
		TEXT("RT maintenu sur un carton ou un kit : utiliser l'outil"),
		TEXT("B ou LT : pivoter l'objet porté     Stick D : regarder"),
		TEXT("LB / RB : outil précédent / suivant   Croix haut Mains, bas Cutter"),
		TEXT("Menu : pause"),
	};
	static const TCHAR* ToolLines[] = {
		TEXT(""),
		TEXT("Vis cruciformes / charnières -> Tournevis"),
		TEXT("Six pans / hexagonal -> Clé Allen"),
		TEXT("Chevilles / clous / tapoter -> Marteau"),
		TEXT("Emboîter / poser / clipser -> Mains"),
	};
	const ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(GetOwningPlayerController());
	const bool bPad = PC && PC->IsUsingGamepad();
	TArray<const TCHAR*> Lines;
	if (bPad)
	{
		Lines.Append(GamepadLines, UE_ARRAY_COUNT(GamepadLines));
	}
	else
	{
		Lines.Append(KeyboardLines, UE_ARRAY_COUNT(KeyboardLines));
	}
	const int32 FirstToolLine = Lines.Num() + 1;
	Lines.Append(ToolLines, UE_ARRAY_COUNT(ToolLines));
	UFont* Small = HudSmall();
	const int32 N = Lines.Num();
	const float X = 24.f * UI;
	const float Y = 205.f * UI;
	const float LineH = 24.f * UI;
	float MaxW = 0.f;
	for (int32 i = 0; i < N; ++i)
	{
		float TW = 0.f, TH = 0.f;
		MeasureText(Lines[i], TW, TH, Small, 1.f);
		MaxW = FMath::Max(MaxW, TW);
	}
	Panel(X - 10.f * UI, Y - 8.f * UI, MaxW + 24.f * UI, N * LineH + 14.f * UI);
	for (int32 i = 0; i < N; ++i)
	{
		Text(Lines[i], X, Y + i * LineH, i == 0 ? HudOrange : (i >= FirstToolLine ? FLinearColor(1.f, 0.85f, 0.5f) : HudSoft), Small, 1.f);
	}
}

FVector ALivreurHUD::GetObjective(ALivreurGameState* GS, FString& OutLabel) const
{
	FVector Target = LivreurLayout::BoardTransform().GetLocation();
	OutLabel = TEXT("Dépôt : choisir une commande");
	if (GS->Active.IsValid())
	{
		int32 AtDepot = 0;
		for (TActorIterator<ACartonActor> It(GetWorld()); It; ++It)
		{
			if (It->ContractId == GS->Active.Id && It->GetItemState() == EItemState::Libre && LivreurLayout::IsNearDepot(It->GetActorLocation()))
			{
				++AtDepot;
			}
		}
		AClientHouse* House = nullptr;
		for (TActorIterator<AClientHouse> It(GetWorld()); It; ++It)
		{
			if (It->GetHouseIndex() == GS->Active.HouseIndex) { House = *It; break; }
		}
		if (AtDepot > 0)
		{
			Target = LivreurLayout::DepotDeliveryPoint();
			OutLabel = FString::Printf(TEXT("Dépôt : %d carton(s) à charger"), AtDepot);
		}
		else if (House)
		{
			const FClientDef* Client = LivreurData::GetClient(GS->Active.ClientIndex);
			Target = House->GetDeliveryPoint();
			OutLabel = FString::Printf(TEXT("Chez %s"), Client ? *Client->Name : TEXT("le client"));
		}
	}

	return Target;
}

namespace
{
	/** Découpe le segment [A,B] au rectangle (Liang-Barsky). Retourne false s'il est entièrement dehors. */
	bool HudClip(FVector2D& A, FVector2D& B, const FVector2D& Min, const FVector2D& Max)
	{
		float T0 = 0.f, T1 = 1.f;
		const FVector2D D = B - A;
		const float P[4] = { -(float)D.X, (float)D.X, -(float)D.Y, (float)D.Y };
		const float Q[4] = { (float)(A.X - Min.X), (float)(Max.X - A.X), (float)(A.Y - Min.Y), (float)(Max.Y - A.Y) };
		for (int32 i = 0; i < 4; ++i)
		{
			if (FMath::IsNearlyZero(P[i]))
			{
				if (Q[i] < 0.f) { return false; }
				continue;
			}
			const float T = Q[i] / P[i];
			if (P[i] < 0.f) { T0 = FMath::Max(T0, T); }
			else { T1 = FMath::Min(T1, T); }
			if (T0 > T1) { return false; }
		}
		const FVector2D A0 = A;
		A = A0 + D * T0;
		B = A0 + D * T1;
		return true;
	}
}

void ALivreurHUD::DrawGPS(ALivreurGameState* GS, ALivreurCharacter* Char)
{
	if (!GS || !Char || !PlayerOwner || !PlayerOwner->PlayerCameraManager)
	{
		return;
	}
	const float Size = 300.f * UI;
	const FVector2D Min(Canvas->ClipX - Size - 20.f * UI, Canvas->ClipY - Size - 20.f * UI);
	const FVector2D Max = Min + FVector2D(Size, Size);
	const FVector2D Center = (Min + Max) * 0.5f;
	const float MinX = (float)Min.X, MinY = (float)Min.Y, MaxX = (float)Max.X, MaxY = (float)Max.Y;

	ADeliveryTruck* Truck = Char->GetSeatedTruck();
	const FVector Origin3 = Truck ? Truck->GetActorLocation() : Char->GetActorLocation();
	const FVector2D Origin(Origin3.X, Origin3.Y);
	const float Yaw = FMath::DegreesToRadians(PlayerOwner->PlayerCameraManager->GetCameraRotation().Yaw);
	const FVector2D Fwd(FMath::Cos(Yaw), FMath::Sin(Yaw));
	const FVector2D Right(-FMath::Sin(Yaw), FMath::Cos(Yaw));
	const float RadiusCm = Truck ? 26000.f : 13000.f;
	const float Scale = (Size * 0.5f) / RadiusCm;
	auto ToMap = [&](const FVector2D& P)
	{
		const FVector2D Rel = P - Origin;
		return Center + FVector2D(FVector2D::DotProduct(Rel, Right), -FVector2D::DotProduct(Rel, Fwd)) * Scale;
	};
	auto MapLine = [&](const FVector2D& A, const FVector2D& B, const FLinearColor& Color, float Thickness)
	{
		FVector2D SA = ToMap(A), SB = ToMap(B);
		if (HudClip(SA, SB, Min, Max))
		{
			DrawLine((float)SA.X, (float)SA.Y, (float)SB.X, (float)SB.Y, Color, Thickness);
		}
	};
	auto MapDot = [&](const FVector2D& P, float R, const FLinearColor& Color)
	{
		const FVector2D S = ToMap(P);
		const float SX = (float)S.X, SY = (float)S.Y;
		if (SX > MinX + R && SX < MaxX - R && SY > MinY + R && SY < MaxY - R)
		{
			DrawRect(Color, SX - R, SY - R, R * 2.f, R * 2.f);
		}
	};

	// Itinéraire (recalculé 4 fois par seconde)
	FString Label;
	const FVector Target = GetObjective(GS, Label);
	GpsTimer -= GetWorld()->GetDeltaSeconds();
	if (GpsTimer <= 0.f || GpsPath.Num() == 0)
	{
		GpsTimer = 0.25f;
		LivreurGPS::ComputeRoute(Origin, FVector2D(Target.X, Target.Y), GS->UnlockedDistricts, GpsPath);
	}
	else if (GpsPath.Num() > 0)
	{
		GpsPath[0] = Origin;
	}

	// Fond et routes
	Panel(MinX - 4.f * UI, MinY - 4.f * UI, Size + 8.f * UI, Size + 8.f * UI, FLinearColor(0.f, 0.f, 0.f, 0.6f));
	DrawRect(FLinearColor(0.16f, 0.26f, 0.14f, 0.85f), MinX, MinY, Size, Size);
	const float RoadPx = FMath::Max(3.f, LivreurLayout::RoadWidth() * Scale);
	for (const FLivreurRoad& R : LivreurLayout::GetRoads())
	{
		if (R.District < GS->UnlockedDistricts)
		{
			MapLine(R.A, R.B, FLinearColor(0.55f, 0.55f, 0.58f), RoadPx);
		}
	}
	// Dépôt, maisons, client
	const FVector Depot = LivreurLayout::DepotCenter();
	{
		const FVector2D C(Depot.X, Depot.Y);
		const FVector2D H(1600.f, 1000.f);
		MapLine(C + FVector2D(-H.X, -H.Y), C + FVector2D(H.X, -H.Y), FLinearColor(0.3f, 0.6f, 1.f), 3.f);
		MapLine(C + FVector2D(H.X, -H.Y), C + FVector2D(H.X, H.Y), FLinearColor(0.3f, 0.6f, 1.f), 3.f);
		MapLine(C + FVector2D(H.X, H.Y), C + FVector2D(-H.X, H.Y), FLinearColor(0.3f, 0.6f, 1.f), 3.f);
		MapLine(C + FVector2D(-H.X, H.Y), C + FVector2D(-H.X, -H.Y), FLinearColor(0.3f, 0.6f, 1.f), 3.f);
	}
	const TArray<FHouseDef>& HouseDefs = LivreurData::GetHouses();
	for (int32 i = 0; i < HouseDefs.Num(); ++i)
	{
		if (HouseDefs[i].District >= GS->UnlockedDistricts) { continue; }
		const bool bActive = GS->Active.IsValid() && GS->Active.HouseIndex == i;
		MapDot(FVector2D(HouseDefs[i].Location), (bActive ? 7.f : 4.f) * UI,
			bActive ? HudOrange : (HouseDefs[i].Kind == EClientKind::Entreprise ? FLinearColor(0.7f, 0.75f, 0.9f) : FLinearColor(0.95f, 0.9f, 0.8f)));
	}
	// Camion (quand on est à pied) et collègues
	if (!Truck)
	{
		for (TActorIterator<ADeliveryTruck> It(GetWorld()); It; ++It)
		{
			MapDot(FVector2D(It->GetActorLocation()), 5.f * UI, FLinearColor(1.f, 0.6f, 0.1f));
		}
	}
	for (TActorIterator<ALivreurCharacter> It(GetWorld()); It; ++It)
	{
		if (*It != Char && !It->GetSeatedTruck())
		{
			MapDot(FVector2D(It->GetActorLocation()), 3.5f * UI, FLinearColor(0.3f, 1.f, 0.4f));
		}
	}
	// Tracé de l'itinéraire
	for (int32 i = 1; i < GpsPath.Num(); ++i)
	{
		MapLine(GpsPath[i - 1], GpsPath[i], FLinearColor(0.1f, 0.85f, 1.f), FMath::Max(3.f, 5.f * UI));
	}
	// Destination (collée au bord si elle est hors de la carte)
	const FVector2D Dest = ToMap(FVector2D(Target.X, Target.Y));
	const float DX = FMath::Clamp((float)Dest.X, MinX + 8.f * UI, MaxX - 8.f * UI);
	const float DY = FMath::Clamp((float)Dest.Y, MinY + 8.f * UI, MaxY - 8.f * UI);
	DrawRect(FLinearColor::White, DX - 8.f * UI, DY - 8.f * UI, 16.f * UI, 16.f * UI);
	DrawRect(FLinearColor(1.f, 0.25f, 0.2f), DX - 6.f * UI, DY - 6.f * UI, 12.f * UI, 12.f * UI);
	// Flèche du joueur (la carte tourne avec lui : il regarde toujours vers le haut)
	const FVector2D Tip = Center + FVector2D(0.f, -12.f * UI);
	const FVector2D L = Center + FVector2D(-8.f * UI, 9.f * UI);
	const FVector2D Rt = Center + FVector2D(8.f * UI, 9.f * UI);
	for (const TPair<FVector2D, FVector2D>& E : { TPair<FVector2D, FVector2D>(Tip, L), TPair<FVector2D, FVector2D>(L, Rt), TPair<FVector2D, FVector2D>(Rt, Tip) })
	{
		DrawLine((float)E.Key.X, (float)E.Key.Y, (float)E.Value.X, (float)E.Value.Y, FLinearColor::White, 3.f);
	}

	// Consigne de navigation
	float TurnDist = 0.f, Total = 0.f;
	const LivreurGPS::ETurn Turn = LivreurGPS::NextManeuver(GpsPath, TurnDist, Total);
	FString Instruction;
	switch (Turn)
	{
	case LivreurGPS::ETurn::Left:
		Instruction = FString::Printf(TEXT("Dans %d m, tournez à gauche"), FMath::RoundToInt(TurnDist));
		break;
	case LivreurGPS::ETurn::Right:
		Instruction = FString::Printf(TEXT("Dans %d m, tournez à droite"), FMath::RoundToInt(TurnDist));
		break;
	case LivreurGPS::ETurn::Arrived:
		Instruction = TEXT("Vous êtes arrivé !");
		break;
	default:
		Instruction = FString::Printf(TEXT("Continuez tout droit sur %d m"), FMath::RoundToInt(TurnDist));
		break;
	}
	UFont* Medium = HudMedium();
	UFont* Small = HudSmall();
	const FString Line1 = FString::Printf(TEXT("GPS — %s"), *Instruction);
	const FString Line2 = FString::Printf(TEXT("%s — %d m"), *Label, FMath::RoundToInt(Total));
	float W1 = 0.f, W2 = 0.f, TH = 0.f;
	MeasureText(Line1, W1, TH, Medium, 0.95f);
	MeasureText(Line2, W2, TH, Small, 1.f);
	// Le panneau s'élargit vers la gauche si la consigne est plus longue que la carte.
	const float PanelW = FMath::Max(Size + 8.f * UI, FMath::Max(W1, W2) + 20.f * UI);
	const float PanelX = MaxX + 4.f * UI - PanelW;
	const float PanelH = 58.f * UI;
	Panel(PanelX, MinY - PanelH - 8.f * UI, PanelW, PanelH, FLinearColor(0.f, 0.f, 0.f, 0.72f));
	Text(Line1, PanelX + 10.f * UI, MinY - PanelH - 4.f * UI, FLinearColor(0.4f, 0.9f, 1.f), Medium, 0.95f);
	Text(Line2, PanelX + 10.f * UI, MinY - PanelH + 24.f * UI, HudSoft, Small, 1.f);
}
