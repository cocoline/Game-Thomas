#include "LivreurAmbience.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "LivreurAudio.h"
#include "LivreurCharacter.h"
#include "DeliveryTruck.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

namespace
{
	const float AmbLane = 300.f;          // décalage d'une voie par rapport à l'axe de la route
	const float AmbWalkOffset = 125.f;    // milieu du trottoir, au-delà du bord de la chaussée

	struct FAmbRoad
	{
		bool bH = true;
		float Fixed = 0.f;
		float Min = 0.f;
		float Max = 0.f;
	};

	FAmbRoad AmbGetRoad(int32 Index)
	{
		FAmbRoad Out;
		const TArray<FLivreurRoad>& Roads = LivreurLayout::GetRoads();
		if (!Roads.IsValidIndex(Index))
		{
			return Out;
		}
		const FLivreurRoad& R = Roads[Index];
		Out.bH = FMath::IsNearlyEqual(R.A.Y, R.B.Y);
		Out.Fixed = Out.bH ? R.A.Y : R.A.X;
		Out.Min = Out.bH ? FMath::Min(R.A.X, R.B.X) : FMath::Min(R.A.Y, R.B.Y);
		Out.Max = Out.bH ? FMath::Max(R.A.X, R.B.X) : FMath::Max(R.A.Y, R.B.Y);
		return Out;
	}

	FVector AmbAt(const FAmbRoad& R, float Along, float Across, float Z = 0.f)
	{
		return R.bH ? FVector(Along, R.Fixed + Across, Z) : FVector(R.Fixed + Across, Along, Z);
	}

	FVector AmbAxis(const FAmbRoad& R)
	{
		return R.bH ? FVector(1.f, 0.f, 0.f) : FVector(0.f, 1.f, 0.f);
	}

	/** Vecteur "à droite" d'une direction horizontale (repère Unreal : X avant, Y droite). */
	FVector AmbRight(const FVector& Heading)
	{
		return FVector(-Heading.Y, Heading.X, 0.f);
	}

	/** Positions, le long de la route, des routes perpendiculaires qui la croisent. */
	TArray<float> AmbCrossings(int32 Index)
	{
		TArray<float> Out;
		const FAmbRoad R = AmbGetRoad(Index);
		const float HalfW = LivreurLayout::RoadWidth() * 0.5f;
		const TArray<FLivreurRoad>& Roads = LivreurLayout::GetRoads();
		for (int32 i = 0; i < Roads.Num(); ++i)
		{
			if (i == Index) { continue; }
			const FAmbRoad O = AmbGetRoad(i);
			if (O.bH == R.bH) { continue; }
			if (O.Fixed >= R.Min - HalfW && O.Fixed <= R.Max + HalfW && R.Fixed >= O.Min - HalfW && R.Fixed <= O.Max + HalfW)
			{
				Out.Add(O.Fixed);
			}
		}
		return Out;
	}

	/** L'obstacle est-il devant (dans un couloir de largeur 2 x HalfWidth, à moins de Dist) ? */
	bool AmbAhead(const FVector& Pos, const FVector& Fwd, const FVector& Obstacle, float Dist, float HalfWidth)
	{
		const FVector D(Obstacle.X - Pos.X, Obstacle.Y - Pos.Y, 0.f);
		const float F = D.X * Fwd.X + D.Y * Fwd.Y;
		if (F <= 0.f || F > Dist)
		{
			return false;
		}
		const float Lat = FMath::Abs(D.X * Fwd.Y - D.Y * Fwd.X);
		return Lat < HalfWidth;
	}

	/** Point du camion (sur son axe) le plus proche de P. */
	FVector AmbClosestOnTruck(const AActor* Truck, const FVector& P)
	{
		const FVector A = Truck->GetActorLocation();
		const FVector F = Truck->GetActorForwardVector();
		const float T = FMath::Clamp(FVector::DotProduct(P - A, F), -340.f, 340.f);
		return A + F * T;
	}

	APawn* AmbLocalPawn(const UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? PC->GetPawn() : nullptr;
	}

	/**
	 * Optimisation : liste des livreurs à pied et des camions, recalculée une seule fois par image
	 * et partagée par tous les piétons et véhicules (au lieu d'un parcours du monde par habitant).
	 */
	struct FAmbMovers
	{
		uint64 Frame = MAX_uint64;
		const UWorld* World = nullptr;
		TArray<ALivreurCharacter*> Walkers;
		TArray<ADeliveryTruck*> Trucks;
	};

	const FAmbMovers& AmbGetMovers(UWorld* World)
	{
		static FAmbMovers Movers;
		if (Movers.Frame != GFrameCounter || Movers.World != World)
		{
			Movers.Frame = GFrameCounter;
			Movers.World = World;
			Movers.Walkers.Reset();
			Movers.Trucks.Reset();
			if (World)
			{
				for (TActorIterator<ALivreurCharacter> It(World); It; ++It)
				{
					if (!It->GetSeatedTruck()) { Movers.Walkers.Add(*It); }
				}
				for (TActorIterator<ADeliveryTruck> It(World); It; ++It)
				{
					Movers.Trucks.Add(*It);
				}
			}
		}
		return Movers;
	}

	/** Les habitants loin du joueur sont mis à jour moins souvent (invisible à cette distance). */
	void AmbThrottleTick(AActor* Actor, float DistToLocal, float FarDist, float FarInterval)
	{
		const float Wanted = DistToLocal > FarDist ? FarInterval : 0.f;
		if (!FMath::IsNearlyEqual(Actor->GetActorTickInterval(), Wanted))
		{
			Actor->SetActorTickInterval(Wanted);
		}
	}

	TArray<TWeakObjectPtr<ATrafficCar>>& AmbCars()
	{
		static TArray<TWeakObjectPtr<ATrafficCar>> List;
		return List;
	}

	const FLinearColor& AmbCarColor(FRandomStream& Rand)
	{
		static const TArray<FLinearColor> Colors = {
			LivreurData::SRGB(200, 30, 30), LivreurData::SRGB(30, 80, 170), LivreurData::SRGB(235, 235, 235),
			LivreurData::SRGB(40, 40, 45), LivreurData::SRGB(150, 155, 160), LivreurData::SRGB(40, 130, 70),
			LivreurData::SRGB(240, 190, 30), LivreurData::SRGB(110, 60, 140), LivreurData::SRGB(90, 170, 210)
		};
		return Colors[Rand.RandRange(0, Colors.Num() - 1)];
	}
}

// ---------------------------------------------------------------------------
// Apparition
// ---------------------------------------------------------------------------

void LivreurAmbience::SpawnDistrict(UWorld* World, int32 District)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	FRandomStream Rand(4242 + District * 97);
	const TArray<FLivreurRoad>& Roads = LivreurLayout::GetRoads();
	FBox2D Bounds(ForceInit);
	bool bBus = false;

	for (int32 i = 0; i < Roads.Num(); ++i)
	{
		if (Roads[i].District != District) { continue; }
		const FAmbRoad R = AmbGetRoad(i);
		const float Len = R.Max - R.Min;
		Bounds += FVector2D(Roads[i].A);
		Bounds += FVector2D(Roads[i].B);

		// Piétons sur les deux trottoirs
		// (moins de passants en qualité graphique basse ou moyenne)
		const int32 NumPeds = FMath::Clamp(FMath::RoundToInt(Len / 2600.f * LivreurStatics::DetailFactor()), 1, 10);
		for (int32 p = 0; p < NumPeds; ++p)
		{
			const float Along = FMath::Lerp(R.Min + 300.f, R.Max - 300.f, (p + Rand.FRandRange(0.1f, 0.9f)) / NumPeds);
			const float Side = (p % 2 == 0) ? 1.f : -1.f;
			const FTransform T(FRotator::ZeroRotator, AmbAt(R, Along, Side * 700.f));
			if (APedestrianActor* Ped = World->SpawnActorDeferred<APedestrianActor>(APedestrianActor::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Ped->InitWalker(i, Side, Along, Rand.RandRange(1, 1000000));
				Ped->FinishSpawning(T);
			}
		}

		// Circulation
		const int32 NumCars = FMath::Clamp(FMath::RoundToInt(Len / 6500.f), 1, 4);
		for (int32 c = 0; c < NumCars; ++c)
		{
			const float Along = FMath::Lerp(R.Min + 1500.f, R.Max - 1500.f, (c + 0.5f) / NumCars);
			int32 Kind = Rand.FRand() < 0.3f ? 1 : 0;
			// Rien ne démarre devant le dépôt (X entre -2500 et 2500 sur la rue principale) : l'entrée reste dégagée.
			if (District == 0 && R.bH && FMath::Abs(Along) < 2500.f)
			{
				continue;
			}
			if (!bBus && District == 0 && R.bH)
			{
				Kind = 2; // la ligne de bus de la rue principale
				bBus = true;
			}
			const FTransform T(FRotator::ZeroRotator, AmbAt(R, Along, 0.f));
			if (ATrafficCar* Car = World->SpawnActorDeferred<ATrafficCar>(ATrafficCar::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Car->InitCar(i, Along, (c % 2 == 0) ? 1.f : -1.f, Kind, Rand.RandRange(1, 1000000));
				Car->FinishSpawning(T);
			}
		}
	}

	// Oiseaux
	if (Bounds.bIsValid)
	{
		const int32 NumFlocks = District == 0 ? 2 : 1;
		for (int32 f = 0; f < NumFlocks; ++f)
		{
			const FVector Center(Rand.FRandRange(Bounds.Min.X, Bounds.Max.X), Rand.FRandRange(Bounds.Min.Y - 2000.f, Bounds.Max.Y + 2000.f), 0.f);
			World->SpawnActor<ABirdFlock>(ABirdFlock::StaticClass(), FTransform(Center));
		}
	}
}

void LivreurAmbience::SpawnSitter(UWorld* World, const FTransform& BenchTransform, int32 Seed)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (APedestrianActor* Ped = World->SpawnActorDeferred<APedestrianActor>(APedestrianActor::StaticClass(), BenchTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Ped->InitSitter(Seed);
		Ped->FinishSpawning(BenchTransform);
	}
}

// ---------------------------------------------------------------------------
// Piétons
// ---------------------------------------------------------------------------

APedestrianActor::APedestrianActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetCanBeDamaged(false);
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	LivreurMannequin::Create(this, SceneRoot, Parts, TEXT("Pieton"));
	// Optimisation : les passants ne sont plus dessinés au-delà de 150 m
	Parts.ForEachMesh([](UStaticMeshComponent* C)
	{
		if (C->LDMaxDrawDistance <= 0.f)
		{
			C->SetCullDistance(15000.f);
		}
	});
}

void APedestrianActor::InitWalker(int32 InRoad, float InSide, float InAlong, int32 InSeed)
{
	Road = InRoad;
	Side = InSide;
	Along = InAlong;
	Rand.Initialize(InSeed);
	Dir = Rand.FRand() < 0.5f ? 1.f : -1.f;
	Speed = Rand.FRandRange(115.f, 165.f);
	bHasDog = Rand.FRand() < 0.3f;
	bSitter = false;
}

void APedestrianActor::InitSitter(int32 InSeed)
{
	Rand.Initialize(InSeed);
	bSitter = true;
	bHasDog = false;
}

void APedestrianActor::BeginPlay()
{
	Super::BeginPlay();
	FLivreurAppearance A = LivreurData::MakeRandomAppearance(Rand);
	A.Name = FString();
	if (A.HatType == 2) { A.HatType = 0; } // pas de casque de chantier en promenade
	LivreurMannequin::Apply(Parts, A);
	if (Parts.Logo)
	{
		Parts.Logo->SetVisibility(false);
	}
	Time = Rand.FRandRange(0.f, 10.f);
	BarkTimer = Rand.FRandRange(3.f, 12.f);

	if (bSitter)
	{
		// Assis sur le banc : le bassin descend au niveau de l'assise
		Parts.Root->SetRelativeLocation(FVector(8.f, 0.f, -40.f));
		LivreurMannequin::Animate(Parts, 0.f, 0.f, false, true);
		SetActorTickInterval(0.25f);
		return;
	}

	if (bHasDog)
	{
		using namespace LivreurStatics;
		DogRoot = NewObject<USceneComponent>(this);
		DogRoot->SetupAttachment(SceneRoot);
		DogRoot->SetRelativeLocation(FVector(70.f, 45.f, 0.f));
		DogRoot->RegisterComponent();
		AddInstanceComponent(DogRoot);
		static const FLinearColor Coats[] = { LivreurData::SRGB(140, 90, 50), LivreurData::SRGB(30, 30, 30), LivreurData::SRGB(235, 225, 210), LivreurData::SRGB(200, 150, 70) };
		const FLinearColor Coat = Coats[Rand.RandRange(0, 3)];
		const FLinearColor Dark = LivreurData::SRGB(25, 20, 18);
		AddShape(this, DogRoot, EShape::Cube, FVector(0.f, 0.f, 32.f), FVector(52.f, 22.f, 22.f), Coat, false);
		AddShape(this, DogRoot, EShape::Cube, FVector(31.f, 0.f, 47.f), FVector(20.f, 18.f, 18.f), Coat, false);
		AddShape(this, DogRoot, EShape::Cube, FVector(44.f, 0.f, 43.f), FVector(12.f, 10.f, 8.f), Coat, false);
		AddShape(this, DogRoot, EShape::Sphere, FVector(51.f, 0.f, 45.f), FVector(5.f, 5.f, 5.f), Dark, false);
		AddShape(this, DogRoot, EShape::Cube, FVector(27.f, -8.f, 58.f), FVector(5.f, 5.f, 10.f), Dark, false);
		AddShape(this, DogRoot, EShape::Cube, FVector(27.f, 8.f, 58.f), FVector(5.f, 5.f, 10.f), Dark, false);
		for (const FVector2D& L : { FVector2D(18.f, -8.f), FVector2D(18.f, 8.f), FVector2D(-18.f, -8.f), FVector2D(-18.f, 8.f) })
		{
			DogLegs.Add(AddShape(this, DogRoot, EShape::Cube, FVector(L.X, L.Y, 12.f), FVector(6.f, 6.f, 24.f), Coat, false));
		}
		DogTail = AddShape(this, DogRoot, EShape::Cube, FVector(-32.f, 0.f, 44.f), FVector(18.f, 4.f, 4.f), Coat, false, FRotator(30.f, 0.f, 0.f));
	}
	UpdateWalk(0.f);
}

void APedestrianActor::EndPlay(const EEndPlayReason::Type Reason)
{
	Super::EndPlay(Reason);
}

FVector APedestrianActor::RoadPoint(float InAlong, float Across) const
{
	return AmbAt(AmbGetRoad(Road), InAlong, Across, 4.f);
}

void APedestrianActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (bSitter)
	{
		// Petit mouvement de tête de temps en temps
		if (Parts.Head)
		{
			const float Look = FMath::Sin(Time * 0.4f) * 25.f;
			Parts.Head->SetRelativeRotation(FRotator(0.f, Look, 0.f));
		}
		return;
	}
	UpdateWalk(DeltaSeconds);
	const APawn* Local = AmbLocalPawn(GetWorld());
	AmbThrottleTick(this, Local ? FVector::Dist2D(Local->GetActorLocation(), GetActorLocation()) : 0.f, 9000.f, 0.2f);
}

void APedestrianActor::UpdateWalk(float DeltaSeconds)
{
	const FAmbRoad R = AmbGetRoad(Road);
	const FVector Heading = AmbAxis(R) * Dir;
	const float Across = Side * (LivreurLayout::RoadWidth() * 0.5f + AmbWalkOffset);
	const FVector Pos = RoadPoint(Along, Across);

	// Arrêt devant un joueur ou le camion
	bool bBlocked = false;
	const FAmbMovers& Movers = AmbGetMovers(GetWorld());
	for (int32 i = 0; i < Movers.Walkers.Num() && !bBlocked; ++i)
	{
		bBlocked = AmbAhead(Pos, Heading, Movers.Walkers[i]->GetActorLocation(), 170.f, 80.f);
	}
	for (int32 i = 0; i < Movers.Trucks.Num() && !bBlocked; ++i)
	{
		bBlocked = AmbAhead(Pos, Heading, AmbClosestOnTruck(Movers.Trucks[i], Pos), 260.f, 170.f);
	}

	// Pauses et demi-tours au hasard
	if (PauseTimer > 0.f)
	{
		PauseTimer -= DeltaSeconds;
	}
	else if (DeltaSeconds > 0.f && Rand.FRand() < DeltaSeconds * 0.03f)
	{
		PauseTimer = Rand.FRandRange(2.f, 6.f);
		if (Rand.FRand() < 0.35f) { Dir = -Dir; }
	}

	const bool bMoving = !bBlocked && PauseTimer <= 0.f;
	if (bMoving)
	{
		Along += Dir * Speed * DeltaSeconds;
		if (Along > R.Max - 150.f) { Along = R.Max - 150.f; Dir = -1.f; }
		if (Along < R.Min + 150.f) { Along = R.Min + 150.f; Dir = 1.f; }
		WalkPhase += DeltaSeconds * Speed / 24.f;
	}
	SetActorLocationAndRotation(RoadPoint(Along, Across), (AmbAxis(R) * Dir).Rotation());

	// Animation (seulement si le joueur local est assez près)
	const APawn* Local = AmbLocalPawn(GetWorld());
	const float DistLocal = Local ? FVector::Dist2D(Local->GetActorLocation(), GetActorLocation()) : 0.f;
	if (DistLocal < 9000.f && WasRecentlyRendered(0.3f))
	{
		LivreurMannequin::Animate(Parts, WalkPhase, bMoving ? 1.f : 0.f, false, false);
		if (DogRoot)
		{
			const float Leg = bMoving ? FMath::Sin(WalkPhase * 2.f) * 30.f : 0.f;
			for (int32 i = 0; i < DogLegs.Num(); ++i)
			{
				DogLegs[i]->SetRelativeRotation(FRotator((i % 2 == 0) ? Leg : -Leg, 0.f, 0.f));
			}
			if (DogTail)
			{
				DogTail->SetRelativeRotation(FRotator(30.f, FMath::Sin(Time * 12.f) * 35.f, 0.f));
			}
		}
	}

	// Le chien aboie quand on passe à côté
	if (DogRoot && Local)
	{
		BarkTimer -= DeltaSeconds;
		if (BarkTimer <= 0.f && DistLocal < 700.f)
		{
			LivreurAudio::Play(this, ELivreurSound::Bark, DogRoot->GetComponentLocation(), false, 0.9f, Rand.FRandRange(0.85f, 1.2f));
			BarkTimer = Rand.FRandRange(10.f, 25.f);
		}
	}
}

// ---------------------------------------------------------------------------
// Circulation
// ---------------------------------------------------------------------------

ATrafficCar::ATrafficCar()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetCanBeDamaged(false);
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void ATrafficCar::InitCar(int32 InRoad, float InAlong, float InDir, int32 InKind, int32 InSeed)
{
	Road = InRoad;
	Along = InAlong;
	Dir = InDir >= 0.f ? 1.f : -1.f;
	Kind = FMath::Clamp(InKind, 0, 2);
	Rand.Initialize(InSeed);
	CruiseSpeed = Kind == 2 ? 750.f : (Kind == 1 ? Rand.FRandRange(850.f, 1050.f) : Rand.FRandRange(950.f, 1300.f));
	Length = Kind == 2 ? 1000.f : (Kind == 1 ? 480.f : 420.f);
	Speed = CruiseSpeed * 0.5f;
}

void ATrafficCar::BeginPlay()
{
	Super::BeginPlay();
	AmbCars().Add(this);
	Build();
	SetActorLocationAndRotation(LanePoint(Along, Dir), (AmbAxis(AmbGetRoad(Road)) * Dir).Rotation());
}

void ATrafficCar::EndPlay(const EEndPlayReason::Type Reason)
{
	AmbCars().RemoveAll([this](const TWeakObjectPtr<ATrafficCar>& C) { return !C.IsValid() || C.Get() == this; });
	Super::EndPlay(Reason);
}

void ATrafficCar::Build()
{
	using namespace LivreurStatics;
	const FLinearColor Paint = AmbCarColor(Rand);
	const FLinearColor Glass = LivreurData::SRGB(40, 55, 75);
	const FLinearColor Tyre = LivreurData::SRGB(22, 22, 24);
	const FLinearColor Dark = LivreurData::SRGB(45, 45, 50);
	const FLinearColor Front = LivreurData::SRGB(255, 245, 200);
	const FLinearColor Back = LivreurData::SRGB(220, 30, 25);

	auto Part = [this](EShape Shape, const FVector& C, const FVector& S, const FLinearColor& Col, const FRotator& Rot = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Comp = AddShape(this, SceneRoot, Shape, C, S, Col, false, Rot);
		if (Comp->LDMaxDrawDistance <= 0.f)
		{
			Comp->SetCullDistance(22000.f); // véhicules invisibles au-delà de 220 m (perdus dans la brume)
		}
		return Comp;
	};
	auto Wheels = [&](float X, float Y, float D)
	{
		for (float SX : { -1.f, 1.f })
		{
			for (float SY : { -1.f, 1.f })
			{
				WheelParts.Add(Part(EShape::Cylindre, FVector(SX * X, SY * Y, D * 0.5f), FVector(D, D, 24.f), Tyre, FRotator(0.f, 0.f, 90.f)));
			}
		}
	};

	if (Kind == 2)
	{
		// Bus de ville
		const FLinearColor Yellow = LivreurData::SRGB(250, 200, 40);
		Part(EShape::Cube, FVector(0.f, 0.f, 175.f), FVector(1000.f, 250.f, 270.f), Yellow);
		Part(EShape::Cube, FVector(0.f, 0.f, 235.f), FVector(940.f, 254.f, 80.f), Glass);
		Part(EShape::Cube, FVector(501.f, 0.f, 215.f), FVector(4.f, 230.f, 140.f), Glass);
		Part(EShape::Cube, FVector(0.f, 0.f, 315.f), FVector(980.f, 240.f, 12.f), LivreurData::SRGB(235, 235, 235));
		Part(EShape::Cube, FVector(300.f, 126.f, 140.f), FVector(110.f, 4.f, 190.f), Glass);
		Part(EShape::Cube, FVector(-150.f, 126.f, 140.f), FVector(110.f, 4.f, 190.f), Glass);
		Part(EShape::Cube, FVector(502.f, -85.f, 70.f), FVector(4.f, 40.f, 18.f), Front);
		Part(EShape::Cube, FVector(502.f, 85.f, 70.f), FVector(4.f, 40.f, 18.f), Front);
		Part(EShape::Cube, FVector(-502.f, -95.f, 80.f), FVector(4.f, 30.f, 30.f), Back);
		Part(EShape::Cube, FVector(-502.f, 95.f, 80.f), FVector(4.f, 30.f, 30.f), Back);
		Wheels(330.f, 112.f, 90.f);
		const FString Line = TEXT("LIGNE 7 - Vis-à-Vis");
		AddText(this, SceneRoot, Line, FVector(0.f, 128.f, 120.f), FRotator(0.f, 90.f, 0.f), 34.f, FColor(30, 30, 30));
		AddText(this, SceneRoot, Line, FVector(0.f, -128.f, 120.f), FRotator(0.f, -90.f, 0.f), 34.f, FColor(30, 30, 30));
		AddText(this, SceneRoot, TEXT("7"), FVector(503.f, 0.f, 290.f), FRotator::ZeroRotator, 40.f, FColor(255, 140, 0));
	}
	else if (Kind == 1)
	{
		// Camionnette d'artisan
		Part(EShape::Cube, FVector(0.f, 0.f, 58.f), FVector(480.f, 190.f, 60.f), Paint);
		Part(EShape::Cube, FVector(-70.f, 0.f, 150.f), FVector(330.f, 186.f, 125.f), Paint);
		Part(EShape::Cube, FVector(150.f, 0.f, 118.f), FVector(110.f, 180.f, 60.f), Paint, FRotator(-25.f, 0.f, 0.f));
		Part(EShape::Cube, FVector(158.f, 0.f, 128.f), FVector(4.f, 168.f, 50.f), Glass, FRotator(-25.f, 0.f, 0.f));
		Part(EShape::Cube, FVector(60.f, 0.f, 150.f), FVector(60.f, 190.f, 40.f), Glass);
		Part(EShape::Cube, FVector(241.f, -65.f, 66.f), FVector(4.f, 34.f, 14.f), Front);
		Part(EShape::Cube, FVector(241.f, 65.f, 66.f), FVector(4.f, 34.f, 14.f), Front);
		Part(EShape::Cube, FVector(-241.f, -75.f, 80.f), FVector(4.f, 24.f, 24.f), Back);
		Part(EShape::Cube, FVector(-241.f, 75.f, 80.f), FVector(4.f, 24.f, 24.f), Back);
		Part(EShape::Cube, FVector(244.f, 0.f, 34.f), FVector(8.f, 194.f, 16.f), Dark);
		Wheels(165.f, 88.f, 68.f);
	}
	else
	{
		// Voiture
		Part(EShape::Cube, FVector(0.f, 0.f, 52.f), FVector(420.f, 180.f, 55.f), Paint);
		Part(EShape::Cube, FVector(-20.f, 0.f, 103.f), FVector(210.f, 166.f, 48.f), Glass);
		Part(EShape::Cube, FVector(-20.f, 0.f, 130.f), FVector(200.f, 170.f, 8.f), Paint);
		Part(EShape::Cube, FVector(211.f, -60.f, 60.f), FVector(4.f, 36.f, 14.f), Front);
		Part(EShape::Cube, FVector(211.f, 60.f, 60.f), FVector(4.f, 36.f, 14.f), Front);
		Part(EShape::Cube, FVector(-211.f, -62.f, 62.f), FVector(4.f, 30.f, 12.f), Back);
		Part(EShape::Cube, FVector(-211.f, 62.f, 62.f), FVector(4.f, 30.f, 12.f), Back);
		Part(EShape::Cube, FVector(214.f, 0.f, 32.f), FVector(8.f, 184.f, 14.f), Dark);
		Part(EShape::Cube, FVector(-214.f, 0.f, 32.f), FVector(8.f, 184.f, 14.f), Dark);
		Wheels(135.f, 84.f, 64.f);
	}
}

FVector ATrafficCar::LanePoint(float InAlong, float InDir) const
{
	const FAmbRoad R = AmbGetRoad(Road);
	const FVector Heading = AmbAxis(R) * InDir;
	return AmbAt(R, InAlong, 0.f, 3.f) + AmbRight(Heading) * AmbLane;
}

bool ATrafficCar::IsBlocked(const FVector& Pos, const FVector& Fwd, bool& bOutByPlayer) const
{
	bOutByPlayer = false;
	const float Dist = Length * 0.5f + 300.f + Speed * 0.6f;
	const float HalfWidth = Kind == 2 ? 230.f : 200.f;
	const FAmbMovers& Movers = AmbGetMovers(GetWorld());
	for (const ALivreurCharacter* Walker : Movers.Walkers)
	{
		if (AmbAhead(Pos, Fwd, Walker->GetActorLocation(), Dist, HalfWidth))
		{
			bOutByPlayer = true;
			return true;
		}
	}
	for (ADeliveryTruck* Truck : Movers.Trucks)
	{
		if (AmbAhead(Pos, Fwd, AmbClosestOnTruck(Truck, Pos), Dist + 100.f, HalfWidth + 80.f))
		{
			bOutByPlayer = true;
			return true;
		}
	}
	for (const TWeakObjectPtr<ATrafficCar>& Weak : AmbCars())
	{
		const ATrafficCar* Other = Weak.Get();
		if (!Other || Other == this || Other->GetWorld() != GetWorld()) { continue; }
		// On suit les véhicules qui vont dans le même sens (les croisements sont gérés à part).
		if (FVector::DotProduct(Other->GetActorForwardVector(), Fwd) < 0.5f && !Other->IsTurning()) { continue; }
		const FVector Back = Other->GetActorLocation() - Other->GetActorForwardVector() * Other->Length * 0.5f;
		if (AmbAhead(Pos, Fwd, Back, Dist, HalfWidth))
		{
			return true;
		}
	}
	return false;
}

void ATrafficCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FAmbRoad R = AmbGetRoad(Road);
	const FVector Axis = AmbAxis(R);
	const float HalfW = LivreurLayout::RoadWidth() * 0.5f;
	HornCooldown -= DeltaSeconds;

	FVector Pos = GetActorLocation();
	FVector Fwd = GetActorForwardVector();
	bool bByPlayer = false;
	const bool bBlocked = IsBlocked(Pos, Fwd, bByPlayer);

	// Priorité aux carrefours : on attend qu'aucun autre véhicule ne soit dedans.
	bool bWaitCrossing = false;
	if (!bTurning)
	{
		static TMap<int32, TArray<float>> CrossCache;
		if (!CrossCache.Contains(Road)) { CrossCache.Add(Road, AmbCrossings(Road)); }
		for (float C : CrossCache[Road])
		{
			const float Ahead = (C - Along) * Dir - HalfW;
			if (Ahead < -Length * 0.5f || Ahead > 600.f + Length * 0.5f) { continue; }
			if (Ahead < 0.f) { continue; } // déjà engagé : on dégage le carrefour
			const FVector Center = AmbAt(R, C, 0.f);
			for (const TWeakObjectPtr<ATrafficCar>& Weak : AmbCars())
			{
				const ATrafficCar* Other = Weak.Get();
				if (!Other || Other == this || Other->GetRoad() == Road || Other->GetWorld() != GetWorld()) { continue; }
				const FVector D = Other->GetActorLocation() - Center;
				if (FMath::Abs(D.X) < HalfW + 150.f && FMath::Abs(D.Y) < HalfW + 150.f)
				{
					bWaitCrossing = true;
				}
			}
		}
	}

	const float Target = (bBlocked || bWaitCrossing) ? 0.f : (bTurning ? 450.f : CruiseSpeed);
	Speed = FMath::FInterpConstantTo(Speed, Target, DeltaSeconds, Target < Speed ? 2600.f : 550.f);

	// Klaxon quand un joueur reste devant
	BlockedTime = (bBlocked && bByPlayer) ? BlockedTime + DeltaSeconds : 0.f;
	if (BlockedTime > 1.5f && HornCooldown <= 0.f)
	{
		LivreurAudio::Play(this, ELivreurSound::Horn, GetActorLocation(), false, Kind == 2 ? 1.f : 0.8f, Kind == 2 ? 0.75f : Rand.FRandRange(0.95f, 1.15f));
		HornCooldown = Rand.FRandRange(8.f, 14.f);
	}

	if (!bTurning)
	{
		Along += Dir * Speed * DeltaSeconds;
		const float End = Dir > 0.f ? R.Max - 250.f - AmbLane : R.Min + 250.f + AmbLane;
		if ((Dir > 0.f && Along >= End) || (Dir < 0.f && Along <= End))
		{
			Along = End;
			bTurning = true;
			TurnAngle = 0.f;
			TurnEnd = End;
		}
		SetActorLocationAndRotation(LanePoint(Along, Dir), (Axis * Dir).Rotation());
	}
	else
	{
		// Demi-tour en arc de cercle vers la voie opposée
		const FVector Heading = Axis * Dir;
		const FVector Right = AmbRight(Heading);
		const float Radius = AmbLane;
		TurnAngle = FMath::Min(PI, TurnAngle + Speed * DeltaSeconds / Radius);
		const FVector Center = AmbAt(R, TurnEnd, 0.f, 3.f);
		const FVector P = Center + Right * Radius * FMath::Cos(TurnAngle) + Heading * Radius * 0.8f * FMath::Sin(TurnAngle);
		const FVector Tangent = (-Right * FMath::Sin(TurnAngle) + Heading * 0.8f * FMath::Cos(TurnAngle)).GetSafeNormal();
		SetActorLocationAndRotation(P, Tangent.Rotation());
		if (TurnAngle >= PI - KINDA_SMALL_NUMBER)
		{
			bTurning = false;
			Dir = -Dir;
			Along = TurnEnd;
		}
	}
	const APawn* Local = AmbLocalPawn(GetWorld());
	AmbThrottleTick(this, Local ? FVector::Dist2D(Local->GetActorLocation(), GetActorLocation()) : 0.f, 12000.f, 0.1f);
}

// ---------------------------------------------------------------------------
// Oiseaux
// ---------------------------------------------------------------------------

ABirdFlock::ABirdFlock()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void ABirdFlock::BeginPlay()
{
	Super::BeginPlay();
	FRandomStream Rand((int32)GetUniqueID());
	Angular = Rand.FRandRange(0.25f, 0.4f) * (Rand.FRand() < 0.5f ? 1.f : -1.f);
	ChirpTimer = Rand.FRandRange(2.f, 8.f);
	const FLinearColor Body = LivreurData::SRGB(35, 35, 40);
	for (int32 i = 0; i < 7; ++i)
	{
		USceneComponent* Bird = NewObject<USceneComponent>(this);
		Bird->SetupAttachment(SceneRoot);
		Bird->RegisterComponent();
		AddInstanceComponent(Bird);
		// Petits et hauts dans le ciel : pas d'ombre (économise le rendu des ombres)
		LivreurStatics::AddShape(this, Bird, EShape::Sphere, FVector::ZeroVector, FVector(26.f, 10.f, 9.f), Body, false)->SetCastShadow(false);
		Wings.Add(LivreurStatics::AddShape(this, Bird, EShape::Cube, FVector(0.f, -16.f, 0.f), FVector(12.f, 30.f, 2.f), Body, false));
		Wings.Add(LivreurStatics::AddShape(this, Bird, EShape::Cube, FVector(0.f, 16.f, 0.f), FVector(12.f, 30.f, 2.f), Body, false));
		Wings.Last()->SetCastShadow(false);
		Wings[Wings.Num() - 2]->SetCastShadow(false);
		Birds.Add(Bird);
		Phases.Add(Rand.FRandRange(0.f, 0.9f) + i * 0.12f);
		Radii.Add(Rand.FRandRange(900.f, 1400.f));
		Heights.Add(Rand.FRandRange(1300.f, 1900.f));
	}
}

void ABirdFlock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	// Vol et battements d'ailes seulement quand la nuée est à l'écran
	for (int32 i = 0; i < Birds.Num() && (Time < 1.f || WasRecentlyRendered(0.5f)); ++i)
	{
		const float A = Phases[i] + Time * Angular;
		const FVector P(FMath::Cos(A) * Radii[i], FMath::Sin(A) * Radii[i], Heights[i] + FMath::Sin(Time * 0.7f + i) * 60.f);
		const float Yaw = FMath::RadiansToDegrees(A) + (Angular > 0.f ? 90.f : -90.f);
		Birds[i]->SetRelativeLocationAndRotation(P, FRotator(0.f, Yaw, 0.f));
		const float Flap = FMath::Sin(Time * 14.f + i * 1.7f) * 35.f;
		if (Wings.IsValidIndex(i * 2 + 1))
		{
			Wings[i * 2]->SetRelativeRotation(FRotator(0.f, 0.f, -Flap));
			Wings[i * 2 + 1]->SetRelativeRotation(FRotator(0.f, 0.f, Flap));
		}
	}

	// Gazouillis quand le joueur passe dans le coin
	const APawn* Local = AmbLocalPawn(GetWorld());
	AmbThrottleTick(this, Local ? FVector::Dist2D(Local->GetActorLocation(), GetActorLocation()) : 0.f, 10000.f, 0.15f);
	if (Local && FVector::Dist2D(Local->GetActorLocation(), GetActorLocation()) < 3500.f)
	{
		ChirpTimer -= DeltaSeconds;
		if (ChirpTimer <= 0.f)
		{
			const FVector Near = Local->GetActorLocation() + FVector(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), 450.f);
			LivreurAudio::Play(this, ELivreurSound::Bird, Near, false, 0.45f, FMath::FRandRange(0.9f, 1.2f));
			ChirpTimer = FMath::FRandRange(6.f, 14.f);
		}
	}
}
