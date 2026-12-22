#include "DepotActor.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "LivreurGameState.h"
#include "Engine/World.h"

ADepotActor::ADepotActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void ADepotActor::BeginPlay()
{
	Super::BeginPlay();
	Build();
}

void ADepotActor::Build()
{
	using namespace LivreurStatics;
	// Repère local : l'acteur est au centre du dépôt, l'ouverture regarde vers +Y (la route).
	const float SX = 3200.f, SY = 2000.f, H = 600.f, T = 30.f;
	const FLinearColor Wall = LivreurData::SRGB(200, 205, 210);
	const FLinearColor Steel = LivreurData::SRGB(90, 100, 115);
	const FLinearColor Concrete = LivreurData::SRGB(150, 150, 145);
	const FLinearColor Orange = LivreurData::SRGB(240, 120, 20);
	const FLinearColor Yellow = LivreurData::SRGB(250, 210, 30);
	const FLinearColor CartonC = LivreurData::SRGB(190, 145, 95);

	AddShape(this, SceneRoot, EShape::Cube, FVector(0, 0, 2.5f), FVector(SX, SY, 5), Concrete);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, -SY * 0.5f + T * 0.5f, H * 0.5f), FVector(SX, T, H), Wall);
	AddShape(this, SceneRoot, EShape::Cube, FVector(-SX * 0.5f + T * 0.5f, 0, H * 0.5f), FVector(T, SY, H), Wall);
	AddShape(this, SceneRoot, EShape::Cube, FVector(SX * 0.5f - T * 0.5f, 0, H * 0.5f), FVector(T, SY, H), Wall);
	// Façade avec grande ouverture de 2000 cm
	const float Open = 2000.f;
	const float Seg = (SX - Open) * 0.5f;
	AddShape(this, SceneRoot, EShape::Cube, FVector(-(Open * 0.5f + Seg * 0.5f), SY * 0.5f - T * 0.5f, H * 0.5f), FVector(Seg, T, H), Wall);
	AddShape(this, SceneRoot, EShape::Cube, FVector((Open * 0.5f + Seg * 0.5f), SY * 0.5f - T * 0.5f, H * 0.5f), FVector(Seg, T, H), Wall);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, SY * 0.5f - T * 0.5f, H - 75.f), FVector(Open, T, 150.f), Orange);
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, 0, H + 15.f), FVector(SX + 100.f, SY + 100.f, 30.f), Steel);

	// Enseigne
	AddText(this, SceneRoot, TEXT("MEUBL'EXPRESS"), FVector(0, SY * 0.5f + 2.f, H - 60.f), FRotator(0, 90, 0), 110.f, FColor::White);
	AddText(this, SceneRoot, TEXT("Livraison & Montage — Dépôt central"), FVector(0, SY * 0.5f + 2.f, H - 130.f), FRotator(0, 90, 0), 40.f, FColor(30, 30, 30));

	// Zone de préparation des commandes (marquage jaune au sol)
	const FVector ZoneCenter = LivreurLayout::CartonSpawnLocation(0) - LivreurLayout::DepotCenter() + FVector(400.f, -200.f, 0.f);
	const float ZX = 1100.f, ZY = 700.f;
	AddShape(this, SceneRoot, EShape::Cube, FVector(ZoneCenter.X, ZoneCenter.Y + ZY * 0.5f, 6.f), FVector(ZX, 12, 1), Yellow, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(ZoneCenter.X, ZoneCenter.Y - ZY * 0.5f, 6.f), FVector(ZX, 12, 1), Yellow, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(ZoneCenter.X - ZX * 0.5f, ZoneCenter.Y, 6.f), FVector(12, ZY, 1), Yellow, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(ZoneCenter.X + ZX * 0.5f, ZoneCenter.Y, 6.f), FVector(12, ZY, 1), Yellow, false);
	AddText(this, SceneRoot, TEXT("ZONE DE PRÉPARATION"), FVector(ZoneCenter.X, ZoneCenter.Y + ZY * 0.5f - 40.f, 7.f), FRotator(90, 90, 0), 40.f, FColor(250, 210, 30));

	// Rayonnages décoratifs remplis de cartons
	FRandomStream Rand(2024);
	for (int32 Rack = 0; Rack < 5; ++Rack)
	{
		const float X = -1200.f + Rack * 600.f;
		const float Y = -SY * 0.5f + 140.f;
		AddShape(this, SceneRoot, EShape::Cube, FVector(X - 240.f, Y, 200.f), FVector(10, 120, 400), Steel);
		AddShape(this, SceneRoot, EShape::Cube, FVector(X + 240.f, Y, 200.f), FVector(10, 120, 400), Steel);
		for (int32 Level = 0; Level < 4; ++Level)
		{
			const float Z = 20.f + Level * 110.f;
			AddShape(this, SceneRoot, EShape::Cube, FVector(X, Y, Z), FVector(490, 120, 6), Orange);
			for (int32 B = 0; B < 3; ++B)
			{
				if (Rand.FRand() < 0.8f)
				{
					const FVector Size(Rand.FRandRange(80.f, 140.f), Rand.FRandRange(60.f, 100.f), Rand.FRandRange(40.f, 80.f));
					AddShape(this, SceneRoot, EShape::Cube, FVector(X - 150.f + B * 150.f, Y, Z + 3.f + Size.Z * 0.5f), Size, CartonC * (0.85f + 0.08f * Rand.RandRange(0, 3))); // 4 teintes : regroupables
				}
			}
		}
	}

	// Place de parking du camion (devant le dépôt)
	const FVector Park = LivreurLayout::TruckParking().GetLocation() - LivreurLayout::DepotCenter();
	AddShape(this, SceneRoot, EShape::Cube, FVector(Park.X - 180.f, Park.Y, 3.f), FVector(10, 760, 1), FLinearColor::White, false);
	AddShape(this, SceneRoot, EShape::Cube, FVector(Park.X + 180.f, Park.Y, 3.f), FVector(10, 760, 1), FLinearColor::White, false);
	AddText(this, SceneRoot, TEXT("CAMION"), FVector(Park.X, Park.Y + 420.f, 4.f), FRotator(90, 90, 0), 60.f, FColor::White);

	// Eclairage intérieur
	for (int32 i = -1; i <= 1; ++i)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(SceneRoot);
		Light->SetRelativeLocation(FVector(i * 1000.f, 0, H - 60.f));
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(900.f);
		Light->SetAttenuationRadius(1800.f);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		AddInstanceComponent(Light);
		AddShape(this, SceneRoot, EShape::Cube, FVector(i * 1000.f, 0, H - 20.f), FVector(200, 30, 8), FLinearColor(1.f, 1.f, 0.95f), false);
	}

	// ---- Design extérieur ----
	{
		const FLinearColor Rib = Wall * 0.88f;
		const FLinearColor Navy = LivreurData::SRGB(30, 50, 100);
		const FLinearColor Dark = LivreurData::SRGB(35, 35, 38);
		const FLinearColor Base = Concrete * 0.8f;
		// Bardage à nervures verticales (arrière, côtés, façade de part et d'autre de l'ouverture)
		for (float X = -SX * 0.5f + 60.f; X < SX * 0.5f - 30.f; X += 120.f)
		{
			AddShape(this, SceneRoot, EShape::Cube, FVector(X, -SY * 0.5f - 4.f, H * 0.5f - 20.f), FVector(10.f, 8.f, H - 40.f), Rib, false);
			if (FMath::Abs(X) > Open * 0.5f + 40.f)
			{
				AddShape(this, SceneRoot, EShape::Cube, FVector(X, SY * 0.5f + 4.f, H * 0.5f - 20.f), FVector(10.f, 8.f, H - 40.f), Rib, false);
			}
		}
		for (float S : { -1.f, 1.f })
		{
			for (float Y = -SY * 0.5f + 60.f; Y < SY * 0.5f - 30.f; Y += 120.f)
			{
				AddShape(this, SceneRoot, EShape::Cube, FVector(S * (SX * 0.5f + 4.f), Y, H * 0.5f - 20.f), FVector(8.f, 10.f, H - 40.f), Rib, false);
			}
			// Bandeau bleu nuit en haut et socle gris en bas des façades latérales
			AddShape(this, SceneRoot, EShape::Cube, FVector(S * (SX * 0.5f + 6.f), 0.f, H - 20.f), FVector(6.f, SY + 12.f, 40.f), Navy, false);
			AddShape(this, SceneRoot, EShape::Cube, FVector(S * (SX * 0.5f + 6.f), 0.f, 30.f), FVector(6.f, SY + 12.f, 60.f), Base, false);
			AddShape(this, SceneRoot, EShape::Cube, FVector(S * (Open * 0.5f + Seg * 0.5f), SY * 0.5f + 6.f, H - 20.f), FVector(Seg, 6.f, 40.f), Navy, false);
			AddShape(this, SceneRoot, EShape::Cube, FVector(S * (Open * 0.5f + Seg * 0.5f), SY * 0.5f + 6.f, 30.f), FVector(Seg, 6.f, 60.f), Base, false);
			// Bord de toit orange
			AddShape(this, SceneRoot, EShape::Cube, FVector(S * (SX * 0.5f + 53.f), 0.f, H + 15.f), FVector(6.f, SY + 112.f, 34.f), Orange, false);
			AddShape(this, SceneRoot, EShape::Cube, FVector(0.f, S * (SY * 0.5f + 53.f), H + 15.f), FVector(SX + 112.f, 6.f, 34.f), Orange, false);
			// Bandes de sécurité jaunes et noires sur les montants de l'ouverture
			for (int32 k = 0; k < 9; ++k)
			{
				AddShape(this, SceneRoot, EShape::Cube, FVector(S * (Open * 0.5f - 6.f), SY * 0.5f + 2.f, 40.f + k * 50.f), FVector(12.f, 8.f, 25.f),
					(k % 2 == 0) ? Yellow : Dark, false);
			}
			// Appliques lumineuses
			AddShape(this, SceneRoot, EShape::Cube, FVector(S * (Open * 0.5f + Seg * 0.5f), SY * 0.5f + 14.f, H - 90.f), FVector(50.f, 16.f, 14.f), LivreurData::SRGB(255, 240, 200), false);
			// Jardinières fleuries de part et d'autre de l'entrée
			const FVector Pot(S * (Open * 0.5f + 250.f), SY * 0.5f + 170.f, 0.f);
			AddShape(this, SceneRoot, EShape::Cylindre, Pot + FVector(0.f, 0.f, 35.f), FVector(110.f, 110.f, 70.f), Concrete * 0.85f, false);
			AddShape(this, SceneRoot, EShape::Sphere, Pot + FVector(0.f, 0.f, 95.f), FVector(100.f, 100.f, 80.f), LivreurData::SRGB(70, 140, 60), false);
			static const uint8 PotFlowers[3][3] = { { 240, 70, 90 }, { 255, 215, 50 }, { 250, 250, 255 } };
			for (int32 k = 0; k < 6; ++k)
			{
				const FVector Dir = FRotator(0.f, k * 60.f + 15.f, 0.f).Vector();
				const uint8* C = PotFlowers[k % 3];
				AddShape(this, SceneRoot, EShape::Sphere, Pot + Dir * 34.f + FVector(0.f, 0.f, 118.f), FVector(16.f), LivreurData::SRGB(C[0], C[1], C[2]), false);
			}
		}
		AddShape(this, SceneRoot, EShape::Cube, FVector(0.f, -SY * 0.5f - 6.f, H - 20.f), FVector(SX + 12.f, 6.f, 40.f), Navy, false);
		AddShape(this, SceneRoot, EShape::Cube, FVector(0.f, -SY * 0.5f - 6.f, 30.f), FVector(SX + 12.f, 6.f, 60.f), Base, false);
		// Lanterneaux et aérateurs sur le toit
		for (int32 i = -1; i <= 1; ++i)
		{
			AddShape(this, SceneRoot, EShape::Cube, FVector(i * 1000.f, 0.f, H + 33.f), FVector(520.f, 320.f, 6.f), Steel * 0.8f, false);
			AddShape(this, SceneRoot, EShape::Cube, FVector(i * 1000.f, 0.f, H + 38.f), FVector(480.f, 280.f, 6.f), LivreurData::SRGB(150, 200, 235), false);
		}
		for (float S : { -1.f, 1.f })
		{
			AddShape(this, SceneRoot, EShape::Cylindre, FVector(S * 1350.f, -650.f, H + 55.f), FVector(60.f, 60.f, 50.f), Steel, false);
			AddShape(this, SceneRoot, EShape::Cone, FVector(S * 1350.f, -650.f, H + 95.f), FVector(80.f, 80.f, 30.f), Steel * 0.9f, false);
		}
	}

	// Optimisation : murs, rayonnages et cartons décoratifs regroupés par forme et couleur
	// (les pièces des améliorations, ajoutées ensuite, restent séparées).
	MergeStaticShapes(this);
}

// ---------------------------------------------------------------------------
// Améliorations visibles du dépôt
// ---------------------------------------------------------------------------

UStaticMeshComponent* ADepotActor::AddLookShape(USceneComponent* Parent, EShape Shape, const FVector& Center, const FVector& Size, const FLinearColor& Color, bool bCollision, const FRotator& Rot)
{
	UStaticMeshComponent* C = LivreurStatics::AddShape(this, Parent ? Parent : SceneRoot.Get(), Shape, Center, Size, Color, bCollision, Rot);
	LookParts.Add(C);
	return C;
}

void ADepotActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>())
	{
		const int32 Tier = GS->GetUpgrade(EUpgradeKind::Depot);
		if (Tier != AppliedTier)
		{
			ApplyLook(Tier);
		}
	}

	// Animations seulement quand le dépôt est à l'écran
	if (!WasRecentlyRendered(0.5f))
	{
		return;
	}

	// Tapis roulant : les cartons défilent vers le quai
	const float BeltStart = -50.f, BeltEnd = 950.f;
	for (int32 i = 0; i < ConveyorBoxes.Num(); ++i)
	{
		const float Span = BeltEnd - BeltStart;
		const float Y = BeltStart + FMath::Fmod(Time * 120.f + i * Span / ConveyorBoxes.Num(), Span);
		ConveyorBoxes[i]->SetRelativeLocation(FVector(750.f, Y, 102.f));
	}
	// Bras robotisé
	if (ArmPivot)
	{
		ArmPivot->SetRelativeRotation(FRotator(0.f, -90.f + FMath::Sin(Time * 0.9f) * 70.f, 0.f));
	}
	// Drapeaux au vent
	for (int32 i = 0; i < Flags.Num(); ++i)
	{
		Flags[i]->SetRelativeRotation(FRotator(0.f, FMath::Sin(Time * 2.3f + i) * 12.f, 0.f));
	}
}

void ADepotActor::ApplyLook(int32 Tier)
{
	using namespace LivreurStatics;
	AppliedTier = Tier;
	for (USceneComponent* C : LookParts)
	{
		if (C) { C->DestroyComponent(); }
	}
	LookParts.Reset();
	ConveyorBoxes.Reset();
	Flags.Reset();
	ArmPivot = nullptr;
	if (Tier <= 0)
	{
		return;
	}

	const FLinearColor Orange = LivreurData::SRGB(240, 120, 20);
	const FLinearColor Dark = LivreurData::SRGB(45, 48, 55);
	const FLinearColor Grey = LivreurData::SRGB(140, 145, 150);
	const FLinearColor Yellow = LivreurData::SRGB(250, 210, 30);
	const FLinearColor Green = LivreurData::SRGB(60, 170, 80);
	const FLinearColor CartonC = LivreurData::SRGB(190, 145, 95);
	auto AddLabel = [this](const FString& Text, const FVector& Loc, const FRotator& Rot, float Size, const FColor& Color)
	{
		if (UTextRenderComponent* T = AddText(this, SceneRoot, Text, Loc, Rot, Size, Color))
		{
			LookParts.Add(T);
		}
	};

	// Palier 1 : dépôt rénové (chariot élévateur, allées balisées, banderole)
	{
		const FVector F(-1050.f, -560.f, 0.f);
		AddLookShape(nullptr, EShape::Cube, F + FVector(0.f, 0.f, 55.f), FVector(160.f, 100.f, 70.f), Orange, true);
		for (float X : { -55.f, 45.f })
		{
			for (float Y : { -45.f, 45.f })
			{
				AddLookShape(nullptr, EShape::Cube, F + FVector(X, Y, 150.f), FVector(6.f, 6.f, 120.f), Dark);
				AddLookShape(nullptr, EShape::Cylindre, F + FVector(X, Y * 1.15f, 20.f), FVector(40.f, 40.f, 18.f), Dark, false, FRotator(0.f, 0.f, 90.f));
			}
		}
		AddLookShape(nullptr, EShape::Cube, F + FVector(-5.f, 0.f, 212.f), FVector(130.f, 104.f, 6.f), Dark);
		AddLookShape(nullptr, EShape::Cube, F + FVector(90.f, 0.f, 130.f), FVector(10.f, 90.f, 240.f), Dark);
		AddLookShape(nullptr, EShape::Cube, F + FVector(145.f, -30.f, 10.f), FVector(100.f, 12.f, 5.f), Grey);
		AddLookShape(nullptr, EShape::Cube, F + FVector(145.f, 30.f, 10.f), FVector(100.f, 12.f, 5.f), Grey);
		AddLookShape(nullptr, EShape::Cube, F + FVector(150.f, 0.f, 45.f), FVector(70.f, 70.f, 60.f), CartonC);
		for (float X : { -1050.f, 1050.f })
		{
			AddLookShape(nullptr, EShape::Cube, FVector(X, 175.f, 6.f), FVector(24.f, 1550.f, 1.f), Green);
		}
		AddLookShape(nullptr, EShape::Cube, FVector(0.f, -982.f, 430.f), FVector(6.f, 900.f, 110.f), Orange, false, FRotator(0.f, 90.f, 0.f));
		AddLabel(TEXT("DÉPÔT RÉNOVÉ - Meubl'Express"), FVector(0.f, -978.f, 430.f), FRotator(0.f, 90.f, 0.f), 50.f, FColor::White);
	}

	// Palier 2 : quai automatique (tapis roulant, bras robotisé)
	if (Tier >= 2)
	{
		const float X = 750.f;
		AddLookShape(nullptr, EShape::Cube, FVector(X, 450.f, 75.f), FVector(100.f, 1000.f, 12.f), Dark, true);
		AddLookShape(nullptr, EShape::Cube, FVector(X, 450.f, 83.f), FVector(84.f, 1000.f, 3.f), LivreurData::SRGB(25, 25, 25));
		for (float Y = 0.f; Y <= 900.f; Y += 225.f)
		{
			AddLookShape(nullptr, EShape::Cube, FVector(X - 42.f, Y, 36.f), FVector(8.f, 8.f, 72.f), Grey);
			AddLookShape(nullptr, EShape::Cube, FVector(X + 42.f, Y, 36.f), FVector(8.f, 8.f, 72.f), Grey);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			UStaticMeshComponent* Box = AddLookShape(nullptr, EShape::Cube, FVector(X, 0.f, 102.f), FVector(55.f, 45.f, 36.f), CartonC * (0.9f + 0.04f * i));
			ConveyorBoxes.Add(Box);
		}
		// Bras robotisé au bout du tapis
		AddLookShape(nullptr, EShape::Cylindre, FVector(X + 120.f, 900.f, 25.f), FVector(80.f, 80.f, 50.f), Yellow, true);
		ArmPivot = NewObject<USceneComponent>(this);
		ArmPivot->SetupAttachment(SceneRoot);
		ArmPivot->SetRelativeLocation(FVector(X + 120.f, 900.f, 50.f));
		ArmPivot->RegisterComponent();
		AddInstanceComponent(ArmPivot);
		LookParts.Add(ArmPivot);
		AddLookShape(ArmPivot, EShape::Cube, FVector(0.f, 0.f, 75.f), FVector(24.f, 24.f, 150.f), Yellow);
		AddLookShape(ArmPivot, EShape::Sphere, FVector(0.f, 0.f, 150.f), FVector(34.f, 34.f, 34.f), Dark);
		AddLookShape(ArmPivot, EShape::Cube, FVector(65.f, 0.f, 150.f), FVector(130.f, 20.f, 20.f), Yellow);
		AddLookShape(ArmPivot, EShape::Cube, FVector(132.f, 0.f, 128.f), FVector(16.f, 44.f, 36.f), Dark);
		AddLookShape(nullptr, EShape::Cube, FVector(X, 450.f, 320.f), FVector(6.f, 420.f, 70.f), Dark, false);
		AddLabel(TEXT("QUAI AUTOMATIQUE"), FVector(X - 5.f, 450.f, 320.f), FRotator(0.f, 180.f, 0.f), 40.f, FColor(120, 255, 140));
		AddLookShape(nullptr, EShape::Sphere, FVector(X, -60.f, 120.f), FVector(20.f, 20.f, 20.f), LivreurData::SRGB(60, 255, 90));
	}

	// Palier 3 : dépôt premium (toit solaire, enseigne, drapeaux, plantes)
	if (Tier >= 3)
	{
		for (float X = -1300.f; X <= 1300.f; X += 520.f)
		{
			for (float Y : { -600.f, 0.f, 600.f })
			{
				AddLookShape(nullptr, EShape::Cube, FVector(X, Y, 665.f), FVector(460.f, 270.f, 8.f), LivreurData::SRGB(25, 45, 95), false, FRotator(0.f, 0.f, 18.f));
				AddLookShape(nullptr, EShape::Cube, FVector(X, Y + 100.f, 650.f), FVector(10.f, 10.f, 40.f), Grey);
			}
		}
		AddLookShape(nullptr, EShape::Cube, FVector(0.f, 1040.f, 700.f), FVector(900.f, 10.f, 120.f), Dark);
		AddLabel(TEXT("- PREMIUM -"), FVector(0.f, 1047.f, 700.f), FRotator(0.f, 90.f, 0.f), 90.f, FColor(255, 200, 40));
		const FLinearColor FlagColors[] = { Orange, LivreurData::SRGB(240, 240, 240), LivreurData::SRGB(30, 80, 170) };
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector Base(-1300.f - i * 160.f, 1250.f, 0.f);
			AddLookShape(nullptr, EShape::Cylindre, Base + FVector(0.f, 0.f, 350.f), FVector(10.f, 10.f, 700.f), Grey, true);
			UStaticMeshComponent* Flag = AddLookShape(nullptr, EShape::Cube, Base + FVector(65.f, 0.f, 640.f), FVector(120.f, 4.f, 80.f), FlagColors[i]);
			Flags.Add(Flag);
		}
		for (const FVector& P : { FVector(-1450.f, 850.f, 0.f), FVector(-1450.f, -450.f, 0.f), FVector(1350.f, 850.f, 0.f) })
		{
			AddLookShape(nullptr, EShape::Cylindre, P + FVector(0.f, 0.f, 25.f), FVector(60.f, 60.f, 50.f), LivreurData::SRGB(170, 90, 50), true);
			AddLookShape(nullptr, EShape::Sphere, P + FVector(0.f, 0.f, 95.f), FVector(90.f, 90.f, 110.f), LivreurData::SRGB(60, 140, 60));
		}
	}
}
