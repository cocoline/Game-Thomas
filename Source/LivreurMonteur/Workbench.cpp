#include "Workbench.h"
#include "LivreurCharacter.h"
#include "LivreurGameMode.h"
#include "LivreurGameState.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

namespace
{
	// Repère local : l'établi regarde vers +X, les postes sont alignés le long de Y.
	const float WkWidth = 560.f;
	const float WkDepth = 100.f;
	const float WkTopZ = 95.f;
	const float WkPostY[] = { -185.f, 0.f, 185.f };
	const EUpgradeKind WkKinds[] = { EUpgradeKind::Outils, EUpgradeKind::Camion, EUpgradeKind::Depot };
	const int32 WkNumPosts = 3;

	FName WkTag(int32 Post)
	{
		static const FName Tags[] = { FName(TEXT("PosteOutils")), FName(TEXT("PosteCamion")), FName(TEXT("PosteDepot")) };
		return Tags[FMath::Clamp(Post, 0, 2)];
	}

	FString WkWrap(const FString& In, int32 MaxChars)
	{
		TArray<FString> Words;
		In.ParseIntoArray(Words, TEXT(" "));
		FString Out, Line;
		for (const FString& W : Words)
		{
			if (!Line.IsEmpty() && Line.Len() + 1 + W.Len() > MaxChars)
			{
				Out += Line + TEXT("\n");
				Line.Reset();
			}
			Line += Line.IsEmpty() ? W : TEXT(" ") + W;
		}
		return Out + Line;
	}
}

AWorkbench::AWorkbench()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.5f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	auto Part = [this](const TCHAR* Name, const FVector& Center, const FVector& Size)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(SceneRoot);
		LivreurStatics::ConfigureShape(C, EShape::Cube, Center, Size);
		return C;
	};
	Top = Part(TEXT("Top"), FVector(0, 0, WkTopZ - 5.f), FVector(WkDepth, WkWidth, 10.f));
	Shelf = Part(TEXT("Shelf"), FVector(0, 0, 25.f), FVector(WkDepth - 10.f, WkWidth - 20.f, 6.f));
	Pegboard = Part(TEXT("Pegboard"), FVector(-WkDepth * 0.5f + 4.f, 0, WkTopZ + 85.f), FVector(6.f, WkWidth, 170.f));

	auto Zone = [this](const TCHAR* Name, int32 Post)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(SceneRoot);
		LivreurStatics::ConfigureShape(C, EShape::Cube, FVector(10.f, WkPostY[Post], 160.f), FVector(WkDepth + 20.f, 175.f, 320.f));
		C->SetHiddenInGame(true);
		C->SetCastShadow(false);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		C->SetCanEverAffectNavigation(false);
		C->ComponentTags.Add(WkTag(Post));
		return C;
	};
	ZoneOutils = Zone(TEXT("ZoneOutils"), 0);
	ZoneCamion = Zone(TEXT("ZoneCamion"), 1);
	ZoneDepot = Zone(TEXT("ZoneDepot"), 2);
}

void AWorkbench::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		BuildDecor();
		RefreshPosts();
	}
}

void AWorkbench::BuildDecor()
{
	using namespace LivreurStatics;
	const FLinearColor Wood = LivreurData::SRGB(170, 120, 70);
	const FLinearColor WoodDark = LivreurData::SRGB(120, 80, 45);
	const FLinearColor Peg = LivreurData::SRGB(200, 170, 120);
	const FLinearColor Steel = LivreurData::SRGB(110, 115, 125);
	const FLinearColor Dark = LivreurData::SRGB(30, 32, 38);
	const FLinearColor Orange = LivreurData::SRGB(240, 120, 20);
	SetColor(Top, Wood);
	SetColor(Shelf, WoodDark);
	SetColor(Pegboard, Peg);

	// Pieds et traverse
	for (const FVector2D& L : { FVector2D(1.f, 1.f), FVector2D(1.f, -1.f), FVector2D(-1.f, 1.f), FVector2D(-1.f, -1.f) })
	{
		AddShape(this, SceneRoot, EShape::Cube, FVector(L.X * (WkDepth * 0.5f - 8.f), L.Y * (WkWidth * 0.5f - 10.f), WkTopZ * 0.5f - 5.f), FVector(10.f, 10.f, WkTopZ - 10.f), WoodDark);
	}
	// Etau au bord de l'établi
	AddShape(this, SceneRoot, EShape::Cube, FVector(WkDepth * 0.5f - 10.f, -WkWidth * 0.5f + 30.f, WkTopZ + 10.f), FVector(22.f, 30.f, 20.f), Steel, false);
	AddShape(this, SceneRoot, EShape::Cylindre, FVector(WkDepth * 0.5f + 8.f, -WkWidth * 0.5f + 30.f, WkTopZ + 12.f), FVector(4.f, 4.f, 30.f), Steel, false, FRotator(90.f, 0.f, 0.f));

	// Séparateurs entre les postes et lampe d'atelier
	for (float Y : { -92.f, 92.f })
	{
		AddShape(this, SceneRoot, EShape::Cube, FVector(-WkDepth * 0.5f + 9.f, Y, WkTopZ + 85.f), FVector(4.f, 4.f, 170.f), WoodDark, false);
	}
	AddShape(this, SceneRoot, EShape::Cube, FVector(-WkDepth * 0.5f + 30.f, 0.f, WkTopZ + 300.f), FVector(40.f, WkWidth - 40.f, 8.f), Dark, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(-WkDepth * 0.5f + 30.f, 0.f, WkTopZ + 295.f), FVector(30.f, WkWidth - 60.f, 3.f), FLinearColor(1.f, 0.98f, 0.9f), false);

	// Ecrans, titres et voyants de chaque poste
	static const TCHAR* Titles[] = { TEXT("OUTILS"), TEXT("CAMION"), TEXT("DÉPÔT") };
	static const FLinearColor PostColors[] = { LivreurData::SRGB(240, 120, 20), LivreurData::SRGB(30, 110, 200), LivreurData::SRGB(60, 160, 60) };
	for (int32 i = 0; i < WkNumPosts; ++i)
	{
		const float Y = WkPostY[i];
		AddShape(this, SceneRoot, EShape::Cube, FVector(-WkDepth * 0.5f + 2.f, Y, WkTopZ + 235.f), FVector(8.f, 176.f, 120.f), Dark, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(-WkDepth * 0.5f + 3.f, Y, WkTopZ + 300.f - 2.f), FVector(10.f, 176.f, 12.f), PostColors[i], false);
		UTextRenderComponent* Title = AddText(this, SceneRoot, Titles[i], FVector(-WkDepth * 0.5f + 9.f, Y, WkTopZ + 280.f), FRotator::ZeroRotator, 14.f, FColor::White);
		(void)Title;
		UTextRenderComponent* Txt = AddText(this, SceneRoot, TEXT(""), FVector(-WkDepth * 0.5f + 7.f, Y, WkTopZ + 228.f), FRotator::ZeroRotator, 7.5f, FColor::White);
		ScreenTexts.Add(Txt);
		for (int32 t = 0; t < 3; ++t)
		{
			TierLeds.Add(AddShape(this, SceneRoot, EShape::Sphere, FVector(-WkDepth * 0.5f + 7.f, Y - 30.f + t * 30.f, WkTopZ + 182.f), FVector(10.f, 10.f, 10.f), Dark, false));
		}
	}

	// Poste OUTILS : outils accrochés au panneau + caisse à outils
	{
		const float Y = WkPostY[0];
		const float PX = -WkDepth * 0.5f + 12.f;
		// Marteau
		AddShape(this, SceneRoot, EShape::Cube, FVector(PX, Y - 55.f, WkTopZ + 90.f), FVector(4.f, 4.f, 50.f), Wood, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(PX, Y - 55.f, WkTopZ + 118.f), FVector(8.f, 26.f, 9.f), Steel, false);
		// Tournevis
		AddShape(this, SceneRoot, EShape::Cylindre, FVector(PX, Y - 15.f, WkTopZ + 112.f), FVector(8.f, 8.f, 22.f), Orange, false);
		AddShape(this, SceneRoot, EShape::Cylindre, FVector(PX, Y - 15.f, WkTopZ + 86.f), FVector(2.5f, 2.5f, 32.f), Steel, false);
		// Clé Allen et clé plate
		AddShape(this, SceneRoot, EShape::Cube, FVector(PX, Y + 20.f, WkTopZ + 95.f), FVector(3.f, 3.f, 40.f), Dark, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(PX, Y + 28.f, WkTopZ + 115.f), FVector(3.f, 18.f, 3.f), Dark, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(PX, Y + 58.f, WkTopZ + 100.f), FVector(3.f, 6.f, 46.f), Steel, false, FRotator(0.f, 0.f, 15.f));
		// Cutter
		AddShape(this, SceneRoot, EShape::Cube, FVector(PX, Y + 30.f, WkTopZ + 55.f), FVector(4.f, 24.f, 6.f), LivreurData::SRGB(250, 210, 30), false);
		// Caisse à outils sur l'établi
		AddShape(this, SceneRoot, EShape::Cube, FVector(10.f, Y + 30.f, WkTopZ + 16.f), FVector(36.f, 70.f, 32.f), LivreurData::SRGB(200, 30, 30), false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(10.f, Y + 30.f, WkTopZ + 38.f), FVector(4.f, 40.f, 4.f), Dark, false);
	}

	// Poste CAMION : maquette du camion de livraison
	{
		const float Y = WkPostY[1];
		const FVector C(10.f, Y, WkTopZ);
		ModelCab.Add(AddShape(this, SceneRoot, EShape::Cube, C + FVector(0.f, 36.f, 20.f), FVector(44.f, 30.f, 28.f), Orange, false));
		ModelCab.Add(AddShape(this, SceneRoot, EShape::Cube, C + FVector(0.f, 36.f, 35.f), FVector(45.f, 31.f, 2.f), Orange, false));
		AddShape(this, SceneRoot, EShape::Cube, C + FVector(0.f, -12.f, 26.f), FVector(48.f, 66.f, 42.f), FLinearColor(0.95f, 0.95f, 0.95f), false);
		AddShape(this, SceneRoot, EShape::Cube, C + FVector(0.f, 52.f, 24.f), FVector(36.f, 2.f, 12.f), LivreurData::SRGB(150, 200, 230), false);
		for (const FVector2D& W : { FVector2D(22.f, 38.f), FVector2D(-22.f, 38.f), FVector2D(22.f, -30.f), FVector2D(-22.f, -30.f) })
		{
			AddShape(this, SceneRoot, EShape::Cylindre, C + FVector(W.X, W.Y, 7.f), FVector(14.f, 14.f, 6.f), Dark, false, FRotator(0.f, 0.f, 90.f));
		}
		// Trousseau de clés accroché au panneau
		AddShape(this, SceneRoot, EShape::Cylindre, FVector(-WkDepth * 0.5f + 10.f, Y + 55.f, WkTopZ + 120.f), FVector(10.f, 10.f, 2.f), Steel, false, FRotator(90.f, 0.f, 0.f));
		AddShape(this, SceneRoot, EShape::Cube, FVector(-WkDepth * 0.5f + 10.f, Y + 55.f, WkTopZ + 105.f), FVector(2.f, 4.f, 16.f), LivreurData::SRGB(220, 190, 60), false);
	}

	// Poste DÉPÔT : plans étalés et maquette du bâtiment
	{
		const float Y = WkPostY[2];
		AddShape(this, SceneRoot, EShape::Cube, FVector(15.f, Y - 25.f, WkTopZ + 1.f), FVector(60.f, 80.f, 1.f), LivreurData::SRGB(40, 90, 180), false, FRotator(0.f, 8.f, 0.f));
		for (int32 l = 0; l < 4; ++l)
		{
			AddShape(this, SceneRoot, EShape::Cube, FVector(5.f + l * 8.f, Y - 25.f, WkTopZ + 1.8f), FVector(1.5f, 60.f, 0.2f), FLinearColor::White, false, FRotator(0.f, 8.f, 0.f));
		}
		AddShape(this, SceneRoot, EShape::Cube, FVector(5.f, Y + 45.f, WkTopZ + 12.f), FVector(40.f, 56.f, 24.f), LivreurData::SRGB(200, 205, 210), false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(5.f, Y + 45.f, WkTopZ + 25.f), FVector(42.f, 58.f, 2.f), LivreurData::SRGB(90, 100, 115), false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(25.5f, Y + 45.f, WkTopZ + 16.f), FVector(1.f, 34.f, 10.f), Orange, false);
		ModelSolar = AddShape(this, SceneRoot, EShape::Cube, FVector(5.f, Y + 45.f, WkTopZ + 27.f), FVector(32.f, 46.f, 2.f), LivreurData::SRGB(30, 50, 110), false);
		ModelSolar->SetVisibility(false);
		// Mètre ruban et crayon
		AddShape(this, SceneRoot, EShape::Cylindre, FVector(30.f, Y - 70.f, WkTopZ + 4.f), FVector(14.f, 14.f, 7.f), LivreurData::SRGB(250, 210, 30), false);
		AddShape(this, SceneRoot, EShape::Cylindre, FVector(35.f, Y + 5.f, WkTopZ + 1.5f), FVector(2.f, 2.f, 24.f), Orange, false, FRotator(90.f, 30.f, 0.f));
	}
}

void AWorkbench::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_DedicatedServer)
	{
		RefreshPosts();
	}
}

void AWorkbench::RefreshPosts()
{
	const ALivreurGameState* GS = GetWorld() ? GetWorld()->GetGameState<ALivreurGameState>() : nullptr;
	const int32 TeamLevel = GS ? GS->TeamLevel : 1;
	const bool bLevelChanged = TeamLevel != ShownLevel;
	ShownLevel = TeamLevel;
	for (int32 i = 0; i < WkNumPosts; ++i)
	{
		const EUpgradeKind Kind = WkKinds[i];
		const int32 Tier = GS ? GS->GetUpgrade(Kind) : 0;
		if (Tier == Shown[i] && !bLevelChanged)
		{
			continue;
		}
		Shown[i] = Tier;

		FString Txt = FString::Printf(TEXT("Niveau %d / %d\n"), Tier, LivreurProgress::NumTiers());
		if (Tier >= LivreurProgress::NumTiers())
		{
			Txt += TEXT("\nAu maximum !");
		}
		else
		{
			const int32 Next = Tier + 1;
			const int32 Req = LivreurProgress::TierRequiredLevel(Kind, Next);
			Txt += FString::Printf(TEXT("%s\nPrix : %s\n%s"),
				*WkWrap(LivreurProgress::TierDescription(Kind, Next), 30),
				*LivreurStatics::FormatMoney(LivreurProgress::TierCost(Kind, Next)),
				TeamLevel >= Req ? TEXT("Disponible") : *FString::Printf(TEXT("Niveau d'équipe %d requis"), Req));
		}
		if (ScreenTexts.IsValidIndex(i) && ScreenTexts[i])
		{
			LivreurStatics::SetText3D(ScreenTexts[i], Txt);
		}
		for (int32 t = 0; t < 3; ++t)
		{
			if (TierLeds.IsValidIndex(i * 3 + t) && TierLeds[i * 3 + t])
			{
				LivreurStatics::SetColor(TierLeds[i * 3 + t], t < Tier ? FLinearColor(0.3f, 1.f, 0.35f) : LivreurData::SRGB(30, 32, 38));
			}
		}
		if (Kind == EUpgradeKind::Camion)
		{
			// Même livrée que le vrai camion
			FLinearColor Cab = LivreurData::SRGB(240, 120, 20);
			if (Tier == 2) { Cab = LivreurData::SRGB(220, 65, 25); }
			if (Tier >= 3) { Cab = LivreurData::SRGB(25, 45, 115); }
			for (UStaticMeshComponent* C : ModelCab)
			{
				LivreurStatics::SetColor(C, Cab);
			}
		}
		if (Kind == EUpgradeKind::Depot && ModelSolar)
		{
			ModelSolar->SetVisibility(Tier >= 3);
		}
	}
}

int32 AWorkbench::PostFromComp(const UPrimitiveComponent* Comp) const
{
	if (!Comp)
	{
		return -1;
	}
	for (int32 i = 0; i < WkNumPosts; ++i)
	{
		if (Comp->ComponentHasTag(WkTag(i)))
		{
			return i;
		}
	}
	return -1;
}

FText AWorkbench::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const int32 Post = PostFromComp(Comp);
	if (!GS || !By || By->GetCarried() || Post < 0)
	{
		return FText::GetEmpty();
	}
	const EUpgradeKind Kind = WkKinds[Post];
	const int32 Next = GS->GetUpgrade(Kind) + 1;
	if (Next > LivreurProgress::NumTiers() || GS->TeamLevel < LivreurProgress::TierRequiredLevel(Kind, Next))
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("E : Améliorer %s au niveau %d (%s)"), *LivreurProgress::UpgradeName(Kind), Next,
		*LivreurStatics::FormatMoney(LivreurProgress::TierCost(Kind, Next))));
}

FText AWorkbench::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const int32 Post = PostFromComp(Comp);
	if (Post < 0)
	{
		return FText::FromString(TEXT("Etabli d'atelier — visez un poste : Outils, Camion ou Dépôt"));
	}
	const EUpgradeKind Kind = WkKinds[Post];
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const int32 Tier = GS ? GS->GetUpgrade(Kind) : 0;
	if (Tier >= LivreurProgress::NumTiers())
	{
		return FText::FromString(FString::Printf(TEXT("Etabli — %s : amélioration au maximum"), *LivreurProgress::UpgradeName(Kind)));
	}
	const int32 Req = LivreurProgress::TierRequiredLevel(Kind, Tier + 1);
	if (GS && GS->TeamLevel < Req)
	{
		return FText::FromString(FString::Printf(TEXT("Etabli — %s niveau %d : débloqué au niveau d'équipe %d"), *LivreurProgress::UpgradeName(Kind), Tier + 1, Req));
	}
	return FText::FromString(FString::Printf(TEXT("Etabli — %s"), *LivreurProgress::TierDescription(Kind, Tier + 1)));
}

void AWorkbench::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	const int32 Post = PostFromComp(Comp);
	if (Post < 0)
	{
		return;
	}
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->BuyUpgrade(WkKinds[Post], By);
	}
}
