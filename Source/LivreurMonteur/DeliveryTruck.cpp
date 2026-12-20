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
	const float TruckMaxForwardSpeed = 2200.f;  // cm/s (~80 km/h)
	const float TruckMaxReverseSpeed = 700.f;
	const float TruckAcceleration = 850.f;
	const float TruckBrakeDecel = 2400.f;
	const float TruckCoastDecel = 380.f;
	const float TruckHandbrakeDecel = 3200.f;
	const float TruckMaxYawRate = 52.f;         // degrés/s
	const float TruckImpactThreshold = 520.f;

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
	LogoL->SetText(FText::FromString(TEXT("MEUBL'EXPRESS\nLivraison & Montage")));
	LogoR = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LogoR"));
	LogoR->SetupAttachment(Body);
	LivreurStatics::SetupText(LogoR, 46.f, FColor(255, 140, 0));
	LogoR->SetRelativeLocationAndRotation(FVector(-110, 122, 40), FRotator(0, 90, 0));
	LogoR->SetText(FText::FromString(TEXT("MEUBL'EXPRESS\nLivraison & Montage")));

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
