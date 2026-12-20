#include "DepotActor.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

ADepotActor::ADepotActor()
{
	PrimaryActorTick.bCanEverTick = false;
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
					AddShape(this, SceneRoot, EShape::Cube, FVector(X - 150.f + B * 150.f, Y, Z + 3.f + Size.Z * 0.5f), Size, CartonC * Rand.FRandRange(0.85f, 1.1f));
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
}
