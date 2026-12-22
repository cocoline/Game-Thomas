#include "DeliveryTruck.h"
#include "LivreurCharacter.h"
#include "LivreurGameMode.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "CarryableActor.h"
#include "CartonActor.h"
#include "LivreurGameState.h"
#include "LivreurAudio.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Controller.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

namespace
{

	// Grille de chargement : 3 rangées x 3 étages x 2 colonnes
	const float TruckSlotRowX[3] = { 55.f, -80.f, -215.f };
	const float TruckSlotLaneY[2] = { -55.f, 55.f };
	const float TruckSlotLayerZ[3] = { -95.f, -50.f, -5.f };
}

ADeliveryTruck::ADeliveryTruck()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(60.f);

	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	RootComponent = Body;
	Body->InitBoxExtent(FVector(352.f, 122.f, 140.f));
	Body->SetCollisionObjectType(ECC_Vehicle);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Body->SetCollisionResponseToAllChannels(ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	Chassis = MakePart(TEXT("Chassis"), EShape::Cube, FVector(0, 0, -110), FVector(700, 200, 20));
	CabLower = MakePart(TEXT("CabLower"), EShape::Cube, FVector(250, 0, -30), FVector(200, 240, 140));
	CabRoof = MakePart(TEXT("CabRoof"), EShape::Cube, FVector(250, 0, 145), FVector(204, 244, 10));
	Dashboard = MakePart(TEXT("Dashboard"), EShape::Cube, FVector(330, 0, 46), FVector(30, 220, 12));
	SteeringWheel = MakePart(TEXT("SteeringWheel"), EShape::Cylindre, FVector(298, -55, 66), FVector(34, 34, 4), FRotator(60, 0, 0));
	Grille = MakePart(TEXT("Grille"), EShape::Cube, FVector(351, 0, -40), FVector(4, 200, 60));
	HeadlightL = MakePart(TEXT("HeadlightL"), EShape::Cube, FVector(352, -92, -32), FVector(4, 32, 16));
	HeadlightR = MakePart(TEXT("HeadlightR"), EShape::Cube, FVector(352, 92, -32), FVector(4, 32, 16));
	DoorL = MakePart(TEXT("DoorL"), EShape::Cube, FVector(240, -122, -10), FVector(120, 6, 100));
	DoorR = MakePart(TEXT("DoorR"), EShape::Cube, FVector(240, 122, -10), FVector(120, 6, 100));
	CargoFloor = MakePart(TEXT("CargoFloor"), EShape::Cube, FVector(-110, 0, -100), FVector(480, 240, 10));
	CargoWallL = MakePart(TEXT("CargoWallL"), EShape::Cube, FVector(-110, -118, 20), FVector(480, 6, 230));
	CargoWallR = MakePart(TEXT("CargoWallR"), EShape::Cube, FVector(-110, 118, 20), FVector(480, 6, 230));
	CargoFront = MakePart(TEXT("CargoFront"), EShape::Cube, FVector(128, 0, 20), FVector(6, 240, 230));
	CargoRoof = MakePart(TEXT("CargoRoof"), EShape::Cube, FVector(-110, 0, 138), FVector(480, 240, 6));
	Bumper = MakePart(TEXT("Bumper"), EShape::Cube, FVector(-352, 0, -105), FVector(8, 240, 18));

	const FVector PillarPos[4] = { FVector(345, -116, 90), FVector(345, 116, 90), FVector(155, -116, 90), FVector(155, 116, 90) };
	for (int32 i = 0; i < 4; ++i)
	{
		Pillars.Add(MakePart(*FString::Printf(TEXT("Pillar%d"), i), EShape::Cube, PillarPos[i], FVector(8, 8, 100)));
	}

	const float WheelX[3] = { 250.f, -150.f, -270.f };
	int32 W = 0;
	for (float X : WheelX)
	{
		for (float Y : { -112.f, 112.f })
		{
			Wheels.Add(MakePart(*FString::Printf(TEXT("Wheel%d"), W++), EShape::Cylindre, FVector(X, Y, -105.f), FVector(90, 90, 30), FRotator(0, 0, 90)));
		}
	}

	LogoL = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LogoL"));
	LogoL->SetupAttachment(Body);
	LivreurStatics::SetupText(LogoL, 46.f, FColor(255, 140, 0));
	LogoL->SetRelativeLocationAndRotation(FVector(-110, -122, 40), FRotator(0, -90, 0));
	LivreurStatics::SetText3D(LogoL, TEXT("MEUBL'EXPRESS\nLivraison & Montage"));
	LogoR = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LogoR"));
	LogoR->SetupAttachment(Body);
	LivreurStatics::SetupText(LogoR, 46.f, FColor(255, 140, 0));
	LogoR->SetRelativeLocationAndRotation(FVector(-110, 122, 40), FRotator(0, 90, 0));
	LivreurStatics::SetText3D(LogoR, TEXT("MEUBL'EXPRESS\nLivraison & Montage"));

	Cargo.SetNum(NumSlots);
}

UStaticMeshComponent* ADeliveryTruck::MakePart(const TCHAR* Name, EShape Shape, const FVector& Center, const FVector& Size, const FRotator& Rot)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	C->SetupAttachment(Body);
	LivreurStatics::ConfigureShape(C, Shape, Center, Size, Rot);
	// Les pièces visibles servent uniquement aux traces d'interaction ; la boîte racine gère les chocs.
	C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	C->SetCollisionResponseToAllChannels(ECR_Ignore);
	C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	C->SetGenerateOverlapEvents(false);
	return C;
}

void ADeliveryTruck::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADeliveryTruck, Driver);
	DOREPLIFETIME(ADeliveryTruck, Passenger);
	DOREPLIFETIME(ADeliveryTruck, Cargo);
}

void ADeliveryTruck::BeginPlay()
{
	Super::BeginPlay();
	using namespace LivreurStatics;
	const FLinearColor White = LivreurData::SRGB(240, 240, 236);
	const FLinearColor Orange = LivreurData::SRGB(240, 120, 20);
	const FLinearColor Dark = LivreurData::SRGB(35, 35, 38);
	SetColor(Chassis, Dark);
	SetColor(CabLower, Orange);
	SetColor(CabRoof, Orange);
	SetColor(Dashboard, Dark);
	SetColor(SteeringWheel, Dark);
	SetColor(Grille, Dark);
	SetColor(HeadlightL, LivreurData::SRGB(255, 250, 200));
	SetColor(HeadlightR, LivreurData::SRGB(255, 250, 200));
	SetColor(DoorL, LivreurData::SRGB(250, 140, 40));
	SetColor(DoorR, LivreurData::SRGB(250, 140, 40));
	SetColor(CargoFloor, LivreurData::SRGB(120, 100, 80));
	SetColor(CargoWallL, White);
	SetColor(CargoWallR, White);
	SetColor(CargoFront, White);
	SetColor(CargoRoof, White);
	SetColor(Bumper, Dark);
	for (UStaticMeshComponent* P : Pillars) { SetColor(P, Orange); }
	for (UStaticMeshComponent* Wh : Wheels) { SetColor(Wh, LivreurData::SRGB(20, 20, 20)); }

	LastYaw = GetActorRotation().Yaw;
	LastLocation = GetActorLocation();

	if (GetNetMode() != NM_DedicatedServer)
	{
		EngineSound = NewObject<ULivreurLoopSound>(this);
		EngineSound->RegisterComponent();
		EngineSound->Start(&LivreurAudio::GetEngineLoop(), false, false, 0.f);
	}
}

void ADeliveryTruck::ApplyLook(int32 Tier)
{
	using namespace LivreurStatics;
	AppliedLookTier = Tier;
	for (UStaticMeshComponent* C : LookParts)
	{
		if (C) { C->DestroyComponent(); }
	}
	LookParts.Reset();

	auto Add = [this](EShape Shape, const FVector& Center, const FVector& Size, const FLinearColor& Col, const FRotator& Rot = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* P = AddShape(this, Body, Shape, Center, Size, Col, false, Rot);
		LookParts.Add(P);
		return P;
	};

	const FLinearColor Dark = LivreurData::SRGB(35, 35, 38);
	const FLinearColor Chrome = LivreurData::SRGB(200, 205, 215);
	const FLinearColor Amber = LivreurData::SRGB(255, 170, 20);
	FLinearColor Cab = LivreurData::SRGB(245, 125, 25);
	FLinearColor Box = LivreurData::SRGB(244, 243, 238);
	FLinearColor Accent = LivreurData::SRGB(245, 125, 25);
	FLinearColor Accent2 = LivreurData::SRGB(30, 50, 100);
	FString Logo = TEXT("MEUBL'EXPRESS\nLivraison & Montage");
	FColor LogoColor(255, 140, 0);
	if (Tier == 2)
	{
		Cab = LivreurData::SRGB(220, 65, 25);
		Box = LivreurData::SRGB(225, 232, 242);
		Accent = LivreurData::SRGB(220, 65, 25);
		Logo = TEXT("MEUBL'EXPRESS TURBO\nLivraison & Montage");
		LogoColor = FColor(200, 50, 20);
		Accent2 = LivreurData::SRGB(40, 40, 46);
	}
	else if (Tier >= 3)
	{
		Cab = LivreurData::SRGB(25, 45, 115);
		Box = LivreurData::SRGB(248, 248, 252);
		Accent = LivreurData::SRGB(255, 130, 0);
		Logo = TEXT("MEUBL'EXPRESS PRESTIGE\nLivraison & Montage");
		LogoColor = FColor(25, 45, 115);
		Accent2 = LivreurData::SRGB(230, 180, 40);
	}
	SetColor(CabLower, Cab);
	SetColor(CabRoof, Cab);
	SetColor(DoorL, Cab * 1.08f);
	SetColor(DoorR, Cab * 1.08f);
	for (UStaticMeshComponent* P : Pillars) { SetColor(P, Cab); }
	SetColor(CargoWallL, Box);
	SetColor(CargoWallR, Box);
	SetColor(CargoFront, Box);
	SetColor(CargoRoof, Box);
	SetColor(Bumper, Tier >= 3 ? LivreurData::SRGB(230, 180, 40) : Dark);
	SetColor(Grille, Tier >= 3 ? Chrome : Dark);
	LivreurStatics::SetText3D(LogoL, Logo);
	LivreurStatics::SetText3D(LogoR, Logo);
	LogoL->SetTextRenderColor(LogoColor);
	LogoR->SetTextRenderColor(LogoColor);

	const float WheelX[3] = { 250.f, -150.f, -270.f };

	// ---- Design de base (tous les niveaux) ----
	const FLinearColor Red = LivreurData::SRGB(220, 30, 25);
	const FLinearColor Lens = LivreurData::SRGB(255, 252, 225);
	// Pare-chocs avant arrondi et calandre à lamelles
	Add(EShape::Cylindre, FVector(356.f, 0.f, -100.f), FVector(22.f, 22.f, 236.f), Dark, FRotator(0.f, 0.f, 90.f));
	for (int32 k = 0; k < 4; ++k)
	{
		Add(EShape::Cube, FVector(354.f, 0.f, -62.f + k * 12.f), FVector(3.f, 170.f, 4.f), Tier >= 3 ? Chrome : LivreurData::SRGB(70, 72, 80));
	}
	// Visière de pare-brise
	Add(EShape::Cube, FVector(352.f, 0.f, 138.f), FVector(12.f, 246.f, 10.f), Cab * 0.85f);
	for (float S : { -1.f, 1.f })
	{
		// Phares ronds, clignotants, marchepieds
		Add(EShape::Cylindre, FVector(355.f, S * 92.f, -32.f), FVector(20.f, 20.f, 3.f), Lens, FRotator(90.f, 0.f, 0.f));
		Add(EShape::Cube, FVector(353.f, S * 118.f, -32.f), FVector(4.f, 10.f, 12.f), Amber);
		Add(EShape::Cube, FVector(240.f, S * 127.f, -95.f), FVector(60.f, 14.f, 5.f), Dark);
		// Garde-boue et moyeux
		for (float X : WheelX)
		{
			Add(EShape::Cube, FVector(X, S * 112.f, -48.f), FVector(104.f, 34.f, 8.f), Dark);
			Add(EShape::Cylindre, FVector(X, S * 128.f, -105.f), FVector(40.f, 40.f, 3.f), LivreurData::SRGB(150, 155, 165), FRotator(0.f, 0.f, 90.f));
		}
		// Arêtes arrondies du toit de la caisse et montants arrière
		Add(EShape::Cylindre, FVector(-110.f, S * 118.f, 138.f), FVector(14.f, 14.f, 480.f), Box, FRotator(90.f, 0.f, 0.f));
		Add(EShape::Cube, FVector(-352.f, S * 117.f, 20.f), FVector(8.f, 10.f, 236.f), Box * 0.9f);
		// Feux arrière
		Add(EShape::Cube, FVector(-357.f, S * 100.f, -78.f), FVector(4.f, 30.f, 16.f), Red);
		Add(EShape::Cube, FVector(-357.f, S * 76.f, -78.f), FVector(4.f, 14.f, 16.f), Amber);
		// Bandes décoratives sur la caisse (couleurs de la marque)
		Add(EShape::Cube, FVector(-110.f, S * 121.5f, -55.f), FVector(480.f, 1.f, 22.f), Accent);
		Add(EShape::Cube, FVector(-150.f, S * 121.5f, -32.f), FVector(400.f, 1.f, 6.f), Accent2);
		Add(EShape::Cube, FVector(-110.f, S * 121.5f, 128.f), FVector(480.f, 1.f, 6.f), Accent2);
	}
	// Plaques d'immatriculation
	Add(EShape::Cube, FVector(357.f, 0.f, -82.f), FVector(2.f, 52.f, 12.f), FLinearColor::White);
	Add(EShape::Cube, FVector(-357.f, 0.f, -84.f), FVector(2.f, 52.f, 12.f), FLinearColor::White);

	if (Tier >= 1)
	{
		// Camion renforcé : pare-buffle chromé, rétroviseurs, bande latérale, enjoliveurs
		Add(EShape::Cube, FVector(366.f, 0.f, -62.f), FVector(8.f, 210.f, 10.f), Chrome);
		Add(EShape::Cube, FVector(366.f, 0.f, -28.f), FVector(8.f, 210.f, 8.f), Chrome);
		Add(EShape::Cube, FVector(366.f, -80.f, -46.f), FVector(8.f, 8.f, 44.f), Chrome);
		Add(EShape::Cube, FVector(366.f, 80.f, -46.f), FVector(8.f, 8.f, 44.f), Chrome);
		for (float S : { -1.f, 1.f })
		{
			Add(EShape::Cube, FVector(332.f, S * 130.f, 62.f), FVector(6.f, 20.f, 4.f), Dark);
			Add(EShape::Cube, FVector(332.f, S * 142.f, 62.f), FVector(10.f, 10.f, 30.f), Dark);
			for (float X : WheelX)
			{
				Add(EShape::Cylindre, FVector(X, S * 131.f, -105.f), FVector(50.f, 50.f, 4.f), Chrome, FRotator(0.f, 0.f, 90.f));
			}
		}
	}
	if (Tier >= 2)
	{
		// Camion pro : rampe de gyrophares, échappements, jupes latérales
		Add(EShape::Cube, FVector(250.f, 0.f, 156.f), FVector(30.f, 170.f, 10.f), Dark);
		Add(EShape::Cube, FVector(250.f, -62.f, 164.f), FVector(24.f, 30.f, 10.f), Amber);
		Add(EShape::Cube, FVector(250.f, 62.f, 164.f), FVector(24.f, 30.f, 10.f), Amber);
		for (float S : { -1.f, 1.f })
		{
			Add(EShape::Cylindre, FVector(140.f, S * 112.f, 70.f), FVector(12.f, 12.f, 200.f), Chrome);
			Add(EShape::Cube, FVector(50.f, S * 122.f, -100.f), FVector(300.f, 4.f, 24.f), Dark);
			Add(EShape::Cube, FVector(-110.f, S * 122.f, -18.f), FVector(480.f, 2.f, 6.f), Dark);
		}
	}
	if (Tier >= 3)
	{
		// Camion turbo : aileron, néons sous caisse, feux bleus, bandes sur les portes
		Add(EShape::Cube, FVector(-330.f, -80.f, 150.f), FVector(10.f, 10.f, 24.f), Dark);
		Add(EShape::Cube, FVector(-330.f, 80.f, 150.f), FVector(10.f, 10.f, 24.f), Dark);
		Add(EShape::Cube, FVector(-335.f, 0.f, 165.f), FVector(30.f, 250.f, 6.f), Accent);
		Add(EShape::Cube, FVector(0.f, 0.f, -128.f), FVector(640.f, 200.f, 2.f), LivreurData::SRGB(40, 230, 255));
		Add(EShape::Cube, FVector(250.f, -20.f, 164.f), FVector(18.f, 16.f, 10.f), LivreurData::SRGB(60, 140, 255));
		Add(EShape::Cube, FVector(250.f, 20.f, 164.f), FVector(18.f, 16.f, 10.f), LivreurData::SRGB(60, 140, 255));
		for (float S : { -1.f, 1.f })
		{
			Add(EShape::Cube, FVector(240.f, S * 126.f, -40.f), FVector(110.f, 2.f, 20.f), Accent);
			Add(EShape::Cube, FVector(-110.f, S * 122.f, 105.f), FVector(480.f, 2.f, 10.f), Accent);
		}
	}
}

float ADeliveryTruck::GetSpeedUpgradeFactor() const
{
	const ALivreurGameState* GS = GetWorld() ? GetWorld()->GetGameState<ALivreurGameState>() : nullptr;
	return GS ? LivreurProgress::TruckSpeedFactor(GS->GetUpgrade(EUpgradeKind::Camion)) : 1.f;
}

void ADeliveryTruck::UpdateEngineSound(float DeltaSeconds)
{
	if (!EngineSound)
	{
		return;
	}
	const bool bRunning = Driver != nullptr;
	const float SpeedAlpha = FMath::Clamp(FMath::Abs(IsLocallyDriven() ? Speed : EstimatedSpeed) / (TruckMaxForwardSpeed * GetSpeedUpgradeFactor()), 0.f, 1.f);
	const float Target = bRunning ? 0.35f + 0.35f * SpeedAlpha : 0.f;
	EngineVolume = FMath::FInterpTo(EngineVolume, Target, DeltaSeconds, 3.f);
	EngineSound->SetVolume(EngineVolume);
	EngineSound->SetPitch(0.7f + 0.9f * SpeedAlpha + (IsLocallyDriven() ? 0.1f * FMath::Abs(Throttle) : 0.f));
}

// ---------------------------------------------------------------------------
// Conduite
// ---------------------------------------------------------------------------

bool ADeliveryTruck::IsLocallyDriven() const
{
	return Driver != nullptr && Driver->IsLocallyControlled();
}

void ADeliveryTruck::SetDriverInput(float InThrottle, float InSteer)
{
	Throttle = FMath::Clamp(InThrottle, -1.f, 1.f);
	Steer = FMath::Clamp(InSteer, -1.f, 1.f);
}

void ADeliveryTruck::SetHandbrake(bool bOn)
{
	bHandbrake = bOn;
}

float ADeliveryTruck::GetSpeedKmh() const
{
	const float S = IsLocallyDriven() ? Speed : EstimatedSpeed;
	return FMath::Abs(S) * 0.036f;
}

void ADeliveryTruck::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Le camion change d'allure quand l'équipe l'améliore (palier répliqué par le GameState).
	{
		// (dans le menu, il n'y a pas d'état de partie : allure de base)
		const ALivreurGameState* LookGS = GetWorld()->GetGameState<ALivreurGameState>();
		const int32 Tier = LookGS ? LookGS->GetUpgrade(EUpgradeKind::Camion) : 0;
		if (Tier != AppliedLookTier)
		{
			ApplyLook(Tier);
		}
	}

	if (IsLocallyDriven())
	{
		Simulate(DeltaSeconds);
		const float Now = GetWorld()->GetTimeSeconds();
		if (!HasAuthority() && Now - LastSyncTime > 1.f / 30.f)
		{
			LastSyncTime = Now;
			Driver->ServerSyncTruck(this, GetActorLocation(), GetActorRotation().Yaw, Speed);
		}
	}
	else if (bHasNetTarget)
	{
		const FVector Loc = GetActorLocation();
		if (FVector::DistSquared(Loc, NetTargetLocation) > FMath::Square(1500.f))
		{
			SetActorLocationAndRotation(NetTargetLocation, NetTargetRotation);
		}
		else
		{
			SetActorLocationAndRotation(FMath::VInterpTo(Loc, NetTargetLocation, DeltaSeconds, 14.f),
				FMath::RInterpTo(GetActorRotation(), NetTargetRotation, DeltaSeconds, 14.f));
		}
	}

	// Vitesse estimée (HUD + roues) et rotation de la vue des occupants locaux
	const FVector Loc = GetActorLocation();
	if (DeltaSeconds > 0.f)
	{
		const float Dir = FVector::DotProduct(Loc - LastLocation, GetActorForwardVector()) >= 0.f ? 1.f : -1.f;
		EstimatedSpeed = FMath::FInterpTo(EstimatedSpeed, Dir * (float)FVector::Dist2D(Loc, LastLocation) / DeltaSeconds, DeltaSeconds, 6.f);
	}
	LastLocation = Loc;

	const float Yaw = GetActorRotation().Yaw;
	const float DeltaYaw = FRotator::NormalizeAxis(Yaw - LastYaw);
	LastYaw = Yaw;
	if (!FMath::IsNearlyZero(DeltaYaw))
	{
		for (ALivreurCharacter* Occupant : { Driver.Get(), Passenger.Get() })
		{
			if (Occupant && Occupant->IsLocallyControlled())
			{
				if (AController* C = Occupant->GetController())
				{
					FRotator R = C->GetControlRotation();
					R.Yaw += DeltaYaw;
					C->SetControlRotation(R);
				}
			}
		}
	}

	UpdateEngineSound(DeltaSeconds);

	const float VisualSpeed = IsLocallyDriven() ? Speed : EstimatedSpeed;
	WheelSpin = FMath::Fmod(WheelSpin - VisualSpeed * DeltaSeconds / 45.f * (180.f / PI), 360.f);
	for (UStaticMeshComponent* Wheel : Wheels)
	{
		Wheel->SetRelativeRotation(FRotator(WheelSpin, 0.f, 90.f));
	}
	if (SteeringWheel)
	{
		SteeringWheel->SetRelativeRotation(FRotator(60.f, 0.f, IsLocallyDriven() ? Steer * 60.f : 0.f));
	}
}

void ADeliveryTruck::Simulate(float DeltaSeconds)
{
	if (bHandbrake)
	{
		Speed = FMath::FInterpConstantTo(Speed, 0.f, DeltaSeconds, TruckHandbrakeDecel);
	}
	else if (FMath::Abs(Throttle) > 0.05f)
	{
		if (Speed * Throttle < 0.f)
		{
			Speed += Throttle * TruckBrakeDecel * DeltaSeconds; // on freine avant de repartir en sens inverse
		}
		else
		{
			Speed += Throttle * TruckAcceleration * GetSpeedUpgradeFactor() * DeltaSeconds;
		}
	}
	else
	{
		Speed = FMath::FInterpConstantTo(Speed, 0.f, DeltaSeconds, TruckCoastDecel);
	}
	Speed = FMath::Clamp(Speed, -TruckMaxReverseSpeed, TruckMaxForwardSpeed * GetSpeedUpgradeFactor());

	const float SpeedAlpha = FMath::Clamp(FMath::Abs(Speed) / 450.f, 0.f, 1.f);
	const float HighSpeedDamp = 1.f - 0.35f * FMath::Clamp(FMath::Abs(Speed) / TruckMaxForwardSpeed, 0.f, 1.f);
	const float Dir = Speed >= 0.f ? 1.f : -1.f;
	FRotator Rot = GetActorRotation();
	Rot.Yaw += Steer * TruckMaxYawRate * SpeedAlpha * HighSpeedDamp * Dir * DeltaSeconds;
	Rot.Pitch = 0.f;
	Rot.Roll = 0.f;
	SetActorRotation(Rot);

	const FVector Delta = Rot.Vector() * Speed * DeltaSeconds;
	FHitResult Hit;
	AddActorWorldOffset(Delta, true, &Hit);
	if (Hit.bBlockingHit)
	{
		const float Impact = FMath::Abs(Speed) * FMath::Abs((float)FVector::DotProduct(Rot.Vector(), Hit.ImpactNormal));
		const FVector Slide = FVector::VectorPlaneProject(Delta * (1.f - Hit.Time), Hit.ImpactNormal);
		AddActorWorldOffset(FVector(Slide.X, Slide.Y, 0.f), true);
		Speed *= (Impact > 300.f) ? -0.2f : 0.7f;
		if (Impact > TruckImpactThreshold)
		{
			ReportImpact(Impact);
		}
	}
}

void ADeliveryTruck::ReportImpact(float ImpactSpeed)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastImpactTime < 1.f)
	{
		return;
	}
	LastImpactTime = Now;
	if (HasAuthority())
	{
		ServerApplyImpact(ImpactSpeed);
	}
	else if (Driver)
	{
		Driver->ServerTruckImpact(this, ImpactSpeed);
	}
}

void ADeliveryTruck::PostNetReceiveLocationAndRotation()
{
	if (IsLocallyDriven())
	{
		return; // le conducteur local fait autorité sur sa propre simulation
	}
	const FRepMovement& Rep = GetReplicatedMovement();
	NetTargetLocation = Rep.Location;
	NetTargetRotation = Rep.Rotation;
	if (!bHasNetTarget)
	{
		bHasNetTarget = true;
		Super::PostNetReceiveLocationAndRotation();
	}
}

void ADeliveryTruck::ServerApplySync(const FVector& Location, float Yaw, float InSpeed)
{
	NetTargetLocation = Location;
	NetTargetRotation = FRotator(0.f, Yaw, 0.f);
	bHasNetTarget = true;
	Speed = InSpeed;
}

void ADeliveryTruck::ServerApplyImpact(float ImpactSpeed)
{
	if (!HasAuthority())
	{
		return;
	}
	float Damage = FMath::Clamp((ImpactSpeed - TruckImpactThreshold) / 40.f + 4.f, 2.f, 45.f);
	if (const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>())
	{
		// Suspensions améliorées et difficulté
		Damage *= LivreurProgress::TruckDamageFactor(GS->GetUpgrade(EUpgradeKind::Camion)) * LivreurProgress::DifficultyDamageFactor(GS->Difficulty);
	}
	LivreurAudio::PlayAll(this, ELivreurSound::Crash, GetActorLocation());
	int32 Count = 0;
	for (ACarryableActor* Item : Cargo)
	{
		if (ACartonActor* Carton = Cast<ACartonActor>(Item))
		{
			Carton->AddDamage(Damage);
			++Count;
		}
	}
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->OnTruckImpact(Damage, Count);
	}
}

void ADeliveryTruck::ResetTo(const FTransform& Transform)
{
	EjectEveryone();
	Speed = 0.f;
	Throttle = Steer = 0.f;
	bHasNetTarget = false;
	SetActorTransform(Transform, false, nullptr, ETeleportType::TeleportPhysics);
	ForceNetUpdate();
}

// ---------------------------------------------------------------------------
// Places
// ---------------------------------------------------------------------------

FVector ADeliveryTruck::GetSeatLocation(int32 Seat) const
{
	return FVector(228.f, Seat == 0 ? -55.f : 55.f, 30.f);
}

FVector ADeliveryTruck::GetExitLocation(int32 Seat) const
{
	const FVector Local(228.f, Seat == 0 ? -200.f : 200.f, -40.f);
	return GetActorTransform().TransformPosition(Local);
}

void ADeliveryTruck::OnSeatLeft(ALivreurCharacter* Character, int32 Seat)
{
	if (Driver == Character)
	{
		Driver = nullptr;
		Speed = 0.f;
		Throttle = Steer = 0.f;
		bHandbrake = false;
		NetTargetLocation = GetActorLocation();
		NetTargetRotation = GetActorRotation();
	}
	if (Passenger == Character)
	{
		Passenger = nullptr;
	}
	ForceNetUpdate();
}

void ADeliveryTruck::EjectEveryone()
{
	if (!HasAuthority())
	{
		return;
	}
	if (Driver) { Driver->Server_LeaveTruck(); }
	if (Passenger) { Passenger->Server_LeaveTruck(); }
}

// ---------------------------------------------------------------------------
// Chargement
// ---------------------------------------------------------------------------

FVector ADeliveryTruck::GetSlotLocation(int32 Slot) const
{
	// Ordre de remplissage : rangée avant d'abord, puis étages, puis colonnes
	const int32 Row = Slot / 6;
	const int32 Layer = (Slot % 6) / 2;
	const int32 Lane = Slot % 2;
	return FVector(TruckSlotRowX[Row], TruckSlotLaneY[Lane], TruckSlotLayerZ[Layer]);
}

bool ADeliveryTruck::HasFreeSlot() const
{
	for (const ACarryableActor* Item : Cargo)
	{
		if (!Item) { return true; }
	}
	return false;
}

int32 ADeliveryTruck::CountCargo() const
{
	int32 N = 0;
	for (const ACarryableActor* Item : Cargo)
	{
		if (Item) { ++N; }
	}
	return N;
}

bool ADeliveryTruck::LoadCargo(ACarryableActor* Item)
{
	if (!HasAuthority() || !Item)
	{
		return false;
	}
	for (int32 i = 0; i < Cargo.Num(); ++i)
	{
		if (!Cargo[i])
		{
			Cargo[i] = Item;
			Item->InTruck = this;
			Item->SetItemState(EItemState::DansCamion);
			Item->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			Item->SetActorRelativeLocation(GetSlotLocation(i));
			Item->SetActorRelativeRotation(FRotator::ZeroRotator);
			ForceNetUpdate();
			LivreurAudio::PlayAll(this, ELivreurSound::Load, Item->GetActorLocation());
			return true;
		}
	}
	return false;
}

void ADeliveryTruck::RemoveCargo(ACarryableActor* Item)
{
	if (!HasAuthority() || !Item)
	{
		return;
	}
	for (int32 i = 0; i < Cargo.Num(); ++i)
	{
		if (Cargo[i] == Item)
		{
			Cargo[i] = nullptr;
		}
	}
	Item->InTruck = nullptr;
	Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	ForceNetUpdate();
}

ACarryableActor* ADeliveryTruck::GetUnloadCandidate() const
{
	for (int32 i = Cargo.Num() - 1; i >= 0; --i)
	{
		if (Cargo[i])
		{
			return Cargo[i];
		}
	}
	return nullptr;
}

bool ADeliveryTruck::IsCargoComponent(const UPrimitiveComponent* Comp) const
{
	return Comp == CargoFloor.Get() || Comp == CargoWallL.Get() || Comp == CargoWallR.Get() || Comp == CargoFront.Get() || Comp == CargoRoof.Get() || Comp == Bumper.Get();
}

// ---------------------------------------------------------------------------
// Interaction
// ---------------------------------------------------------------------------

FText ADeliveryTruck::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	if (!By)
	{
		return FText::GetEmpty();
	}
	if (const ACarryableActor* Carried = By->GetCarried())
	{
		if (!Carried->CanLoadInTruck())
		{
			return FText::GetEmpty();
		}
		return FText::FromString(HasFreeSlot() ? FString::Printf(TEXT("E : Charger %s dans le camion"), *Carried->GetItemName())
			: FString(TEXT("Le camion est plein !")));
	}
	if (Comp == DoorL.Get())
	{
		return Driver ? FText::GetEmpty() : FText::FromString(TEXT("E : Conduire le camion"));
	}
	if (Comp == DoorR.Get())
	{
		return Passenger ? FText::GetEmpty() : FText::FromString(TEXT("E : Monter côté passager"));
	}
	if (IsCargoComponent(Comp) && GetUnloadCandidate())
	{
		return FText::FromString(TEXT("E : Décharger un colis"));
	}
	return FText::GetEmpty();
}

FText ADeliveryTruck::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	return FText::FromString(FString::Printf(TEXT("Camion Meubl'Express — chargement %d/%d"), CountCargo(), NumSlots));
}

void ADeliveryTruck::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	if (!HasAuthority() || !By)
	{
		return;
	}
	if (ACarryableActor* Carried = By->GetCarried())
	{
		if (!Carried->CanLoadInTruck())
		{
			return;
		}
		if (!HasFreeSlot())
		{
			By->NotifyOwner(TEXT("Le camion est plein !"), FLinearColor(1.f, 0.5f, 0.1f));
			return;
		}
		ACarryableActor* Item = By->Server_ReleaseCarried();
		LoadCargo(Item);
		return;
	}
	if (Comp == DoorL.Get() && !Driver)
	{
		Driver = By;
		LivreurAudio::PlayAll(this, ELivreurSound::Door, DoorL->GetComponentLocation());
		By->Server_SitInTruck(this, 0);
		if (By->GetSeatedTruck() != this)
		{
			Driver = nullptr;
		}
		NetTargetLocation = GetActorLocation();
		NetTargetRotation = GetActorRotation();
		ForceNetUpdate();
		return;
	}
	if (Comp == DoorR.Get() && !Passenger)
	{
		Passenger = By;
		LivreurAudio::PlayAll(this, ELivreurSound::Door, DoorR->GetComponentLocation());
		By->Server_SitInTruck(this, 1);
		if (By->GetSeatedTruck() != this)
		{
			Passenger = nullptr;
		}
		ForceNetUpdate();
		return;
	}
	if (IsCargoComponent(Comp))
	{
		if (ACarryableActor* Item = GetUnloadCandidate())
		{
			By->Server_PickUp(Item);
		}
	}
}
