#include "LivreurWorldBuilder.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "LivreurGameState.h"
#include "Engine/World.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "LivreurAmbience.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Brush.h"
#include "Engine/Level.h"
#include "Components/ModelComponent.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/Volume.h"
#include "EngineUtils.h"

namespace
{
	const float WbWorldHalf = 25000.f;
	const float WbSidewalk = 250.f;

	bool WbIsHorizontal(const FLivreurRoad& R) { return FMath::IsNearlyEqual(R.A.Y, R.B.Y); }

	/** Positions (le long de la route R) où une autre route la croise ou s'y raccorde. */
	TArray<float> WbCrossings(const FLivreurRoad& R)
	{
		const float HalfW = LivreurLayout::RoadWidth() * 0.5f;
		const bool bH = WbIsHorizontal(R);
		const float Fixed = bH ? R.A.Y : R.A.X;
		const float Min = bH ? FMath::Min(R.A.X, R.B.X) : FMath::Min(R.A.Y, R.B.Y);
		const float Max = bH ? FMath::Max(R.A.X, R.B.X) : FMath::Max(R.A.Y, R.B.Y);
		TArray<float> Out;
		for (const FLivreurRoad& O : LivreurLayout::GetRoads())
		{
			if (&O == &R || WbIsHorizontal(O) == bH) { continue; }
			const float OFixed = bH ? O.A.X : O.A.Y;
			const float OMin = bH ? FMath::Min(O.A.Y, O.B.Y) : FMath::Min(O.A.X, O.B.X);
			const float OMax = bH ? FMath::Max(O.A.Y, O.B.Y) : FMath::Max(O.A.X, O.B.X);
			if (OFixed >= Min - HalfW && OFixed <= Max + HalfW && Fixed >= OMin - HalfW && Fixed <= OMax + HalfW)
			{
				Out.Add(OFixed);
			}
		}
		return Out;
	}

	float WbDistToRoad(const FVector2D& P, const FLivreurRoad& R)
	{
		const FVector2D Min(FMath::Min(R.A.X, R.B.X), FMath::Min(R.A.Y, R.B.Y));
		const FVector2D Max(FMath::Max(R.A.X, R.B.X), FMath::Max(R.A.Y, R.B.Y));
		const FVector2D C(FMath::Clamp(P.X, Min.X, Max.X), FMath::Clamp(P.Y, Min.Y, Max.Y));
		return FVector2D::Distance(P, C);
	}
}

ALivreurWorldBuilder::ALivreurWorldBuilder()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.5f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(SceneRoot);
	Sun->SetMobility(EComponentMobility::Movable);
	// Lumière douce et chaude du style low poly : soleil un peu rasant, ombres franches
	Sun->SetRelativeRotation(FRotator(-38.f, 35.f, 0.f));
	Sun->SetIntensity(8.5f);
	Sun->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
	Sun->bAtmosphereSunLight = true;
	Sun->SetCastShadows(true);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(SceneRoot);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->Intensity = 1.45f;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(SceneRoot);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(SceneRoot);
	Fog->SetFogDensity(0.0035f);
	Fog->SetFogInscatteringColor(FLinearColor(0.55f, 0.68f, 0.9f));
}

void ALivreurWorldBuilder::BeginPlay()
{
	Super::BeginPlay();
	HideMapLeftovers();
	BuildGround();
	BuildDistrict(0);
	BuiltDistricts = 1;
	BuildVegetation();
}

void ALivreurWorldBuilder::HideMapLeftovers()
{
	// Toute la ville est générée par le code. Tout ce qui a été chargé avec la carte moteur
	// (cube BSP, meshes, brushes...) se trouve à l'origine, c'est-à-dire sur la route juste devant
	// le dépôt : on le cache et on lui retire sa collision. Les acteurs créés par le jeu n'ont
	// jamais le drapeau RF_WasLoaded, ils ne sont donc pas touchés.
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	int32 Hidden = 0;
	auto HidePrimitive = [&Hidden](UPrimitiveComponent* Prim)
	{
		if (!Prim)
		{
			return;
		}
		if (Prim->IsVisible())
		{
			++Hidden;
		}
		Prim->SetVisibility(false, true);
		Prim->SetHiddenInGame(true, true);
		Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	};

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Leftover = *It;
		if (!Leftover || Leftover == this || Leftover->IsA<AWorldSettings>() || Leftover->IsA<AVolume>())
		{
			continue;
		}
		const bool bFromMap = Leftover->HasAnyFlags(RF_WasLoaded) || Leftover->IsA<AStaticMeshActor>() || Leftover->IsA<ABrush>();
		if (!bFromMap)
		{
			continue;
		}
		TInlineComponentArray<UPrimitiveComponent*> Prims(Leftover);
		for (UPrimitiveComponent* Prim : Prims)
		{
			HidePrimitive(Prim);
		}
		Leftover->SetActorHiddenInGame(true);
		Leftover->SetActorEnableCollision(false);
		UE_LOG(LogTemp, Log, TEXT("Meubl'Express : objet de la carte moteur cache : %s (%s)"), *Leftover->GetName(), *Leftover->GetClass()->GetName());
	}

	// Géométrie BSP de la carte (les "cubes" de brosses sont dessinés par le niveau lui-même)
	for (ULevel* Level : World->GetLevels())
	{
		if (!Level)
		{
			continue;
		}
		for (UModelComponent* Model : Level->ModelComponents)
		{
			HidePrimitive(Model);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Meubl'Express : %d element(s) de la carte moteur caches"), Hidden);
}

void ALivreurWorldBuilder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Les nuages dérivent doucement vers l'est et reviennent de l'autre côté
	for (USceneComponent* Cloud : Clouds)
	{
		if (!Cloud) { continue; }
		FVector L = Cloud->GetRelativeLocation();
		L.X += 120.f * DeltaSeconds;
		if (L.X > 32000.f) { L.X = -22000.f; }
		Cloud->SetRelativeLocation(L);
	}
	// La ville s'agrandit quand l'équipe monte de niveau (valeur répliquée par le GameState).
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const int32 Wanted = GS ? FMath::Clamp(GS->UnlockedDistricts, 1, LivreurProgress::NumDistricts()) : 1;
	while (BuiltDistricts < Wanted)
	{
		BuildDistrict(BuiltDistricts);
		++BuiltDistricts;
	}
}

UInstancedStaticMeshComponent* ALivreurWorldBuilder::MakeInstanced(EShape Shape, const FLinearColor& Color, bool bCollision)
{
	UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(this);
	ISM->SetMobility(EComponentMobility::Movable);
	ISM->SetStaticMesh(LivreurStatics::GetShapeMesh(Shape));
	if (bCollision)
	{
		ISM->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	ISM->SetupAttachment(SceneRoot);
	ISM->RegisterComponent();
	AddInstanceComponent(ISM);
	LivreurStatics::SetColor(ISM, Color);
	return ISM;
}

void ALivreurWorldBuilder::BuildGround()
{
	using namespace LivreurStatics;
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, 0, -50.f), FVector(WbWorldHalf * 2.f, WbWorldHalf * 2.f, 100.f), LivreurData::SRGB(96, 140, 70));
	// Plaine lointaine (sans collision) jusqu'au pied des montagnes de l'horizon
	AddShape(this, SceneRoot, EShape::Cube, FVector(0, 0, -62.f), FVector(160000.f, 160000.f, 100.f), LivreurData::SRGB(88, 132, 66), false);
	// Murs invisibles en bordure de carte (pour ne pas tomber dans le vide)
	const float H = 800.f;
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bX = i < 2;
		const float Sign = (i % 2 == 0) ? 1.f : -1.f;
		UStaticMeshComponent* Wall = AddShape(this, SceneRoot, EShape::Cube,
			bX ? FVector(Sign * WbWorldHalf, 0, H * 0.5f) : FVector(0, Sign * WbWorldHalf, H * 0.5f),
			bX ? FVector(100, WbWorldHalf * 2.f, H) : FVector(WbWorldHalf * 2.f, 100, H), FLinearColor::Gray);
		Wall->SetVisibility(false);
	}
	// Collines à facettes en bord de carte
	FRandomStream Rand(77);
	for (int32 i = 0; i < 18; ++i)
	{
		const float Angle = i * (2.f * PI / 18.f);
		const float R = WbWorldHalf - 1500.f;
		const FVector P(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, -400.f);
		const float S = Rand.FRandRange(3000.f, 6000.f);
		UStaticMeshComponent* Hill = AddShape(this, SceneRoot, EShape::Sphere, P, FVector(S, S, Rand.FRandRange(1500.f, 3000.f)), LivreurData::SRGB(80, 125, 60), false);
		Hill->SetRelativeRotation(FRotator(0.f, Rand.FRandRange(0.f, 360.f), 0.f));
	}
	// Montagnes low poly à l'horizon (cônes à facettes avec un sommet enneigé)
	for (int32 i = 0; i < 22; ++i)
	{
		const float Angle = (i + Rand.FRandRange(-0.3f, 0.3f)) * (2.f * PI / 22.f);
		const float R = WbWorldHalf + Rand.FRandRange(4000.f, 9000.f);
		const float Base = Rand.FRandRange(9000.f, 15000.f);
		const float Height = Rand.FRandRange(7000.f, 13000.f);
		const FVector P(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, Height * 0.5f - 300.f);
		const FRotator Yaw(0.f, Rand.FRandRange(0.f, 360.f), 0.f);
		const FLinearColor Rock = FMath::Lerp(LivreurData::SRGB(105, 115, 130), LivreurData::SRGB(125, 110, 100), Rand.FRand());
		UStaticMeshComponent* Mountain = AddShape(this, SceneRoot, EShape::Cone, P, FVector(Base, Base, Height), Rock, false);
		Mountain->SetRelativeRotation(Yaw);
		Mountain->SetCastShadow(false);
		// Neige : petit cône blanc qui coiffe le sommet (même pente)
		const float Cap = 0.3f;
		UStaticMeshComponent* Snow = AddShape(this, SceneRoot, EShape::Cone, P + FVector(0, 0, Height * (0.5f - Cap * 0.5f) + 15.f),
			FVector(Base * Cap * 1.02f, Base * Cap * 1.02f, Height * Cap), LivreurData::SRGB(245, 248, 255), false);
		Snow->SetRelativeRotation(Yaw);
		Snow->SetCastShadow(false);
	}
	// Nuages low poly : grappes de sphères à facettes, blanches, qui dérivent lentement (voir Tick)
	for (int32 i = 0; i < 14; ++i)
	{
		USceneComponent* Cloud = NewObject<USceneComponent>(this);
		Cloud->SetMobility(EComponentMobility::Movable);
		Cloud->SetupAttachment(SceneRoot);
		Cloud->RegisterComponent();
		AddInstanceComponent(Cloud);
		Cloud->SetRelativeLocation(FVector(Rand.FRandRange(-20000.f, 30000.f), Rand.FRandRange(-20000.f, 20000.f), Rand.FRandRange(5500.f, 8000.f)));
		const int32 Puffs = Rand.RandRange(3, 5);
		for (int32 k = 0; k < Puffs; ++k)
		{
			const float PS = Rand.FRandRange(700.f, 1300.f);
			UStaticMeshComponent* Puff = AddShape(this, Cloud, EShape::Sphere, FVector((k - Puffs * 0.5f) * 650.f, Rand.FRandRange(-250.f, 250.f), Rand.FRandRange(-120.f, 200.f)),
				FVector(PS * 1.3f, PS, PS * 0.7f), FLinearColor(0.97f, 0.98f, 1.f), false);
			Puff->SetRelativeRotation(FRotator(0.f, Rand.FRandRange(0.f, 360.f), 0.f));
			Puff->SetCastShadow(false);
		}
		Clouds.Add(Cloud);
	}
}

bool ALivreurWorldBuilder::IsFreeSpot(const FVector2D& P, float Margin) const
{
	// Toutes les routes et maisons, y compris celles des quartiers pas encore débloqués.
	for (const FLivreurRoad& R : LivreurLayout::GetRoads())
	{
		if (WbDistToRoad(P, R) < LivreurLayout::RoadWidth() * 0.5f + 300.f + Margin) { return false; }
	}
	if (bHasPark && FVector2D::Distance(P, ParkCenter) < 1500.f + Margin) { return false; }
	const FVector Depot = LivreurLayout::DepotCenter();
	if (FMath::Abs(P.X - Depot.X) < 2600.f + Margin && FMath::Abs(P.Y - Depot.Y) < 1700.f + Margin) { return false; }
	for (const FHouseDef& H : LivreurData::GetHouses())
	{
		const float R = FMath::Max(H.Depth, H.Width) * 0.5f + 1300.f + Margin;
		if (FVector2D::Distance(P, FVector2D(H.Location)) < R) { return false; }
	}
	return true;
}

void ALivreurWorldBuilder::BuildVegetation()
{
	UInstancedStaticMeshComponent* Trunks = MakeInstanced(EShape::Cylindre, LivreurData::SRGB(100, 70, 45), true);
	UInstancedStaticMeshComponent* Leaves = MakeInstanced(EShape::Sphere, LivreurData::SRGB(60, 120, 50), false);
	UInstancedStaticMeshComponent* Pines = MakeInstanced(EShape::Cone, LivreurData::SRGB(40, 95, 55), false);
	UInstancedStaticMeshComponent* LeavesLight = MakeInstanced(EShape::Sphere, LivreurData::SRGB(110, 160, 60), false);
	UInstancedStaticMeshComponent* Autumn = MakeInstanced(EShape::Sphere, LivreurData::SRGB(225, 140, 50), false);
	UInstancedStaticMeshComponent* Rocks = MakeInstanced(EShape::Sphere, LivreurData::SRGB(130, 130, 140), true);
	UInstancedStaticMeshComponent* Bushes = MakeInstanced(EShape::Sphere, LivreurData::SRGB(70, 135, 55), false);

	FRandomStream Rand(1234);
	int32 Placed = 0;
	for (int32 Try = 0; Try < 2500 && Placed < 260; ++Try)
	{
		const FVector2D P(Rand.FRandRange(-12000.f, 23000.f), Rand.FRandRange(-12000.f, 12000.f));
		if (!IsFreeSpot(P, 0.f))
		{
			continue;
		}
		++Placed;
		const float S = Rand.FRandRange(0.8f, 1.4f);
		const FVector Base(P.X, P.Y, 0.f);
		Trunks->AddInstance(FTransform(FRotator::ZeroRotator, Base + FVector(0, 0, 150.f * S), FVector(0.35f * S, 0.35f * S, 3.f * S)));
		const FRotator Yaw(0.f, Rand.FRandRange(0.f, 360.f), 0.f);
		const float Kind = Rand.FRand();
		if (Kind < 0.5f)
		{
			// Feuillu low poly : grappe de 3 boules à facettes (parfois aux couleurs d'automne)
			UInstancedStaticMeshComponent* Crown = Kind < 0.08f ? Autumn : (Kind < 0.25f ? LeavesLight : Leaves);
			Crown->AddInstance(FTransform(Yaw, Base + FVector(0, 0, 360.f * S), FVector(2.4f * S, 2.4f * S, 2.2f * S)));
			Crown->AddInstance(FTransform(Yaw + FRotator(0.f, 40.f, 0.f), Base + Yaw.RotateVector(FVector(70.f, 50.f, 300.f)) * S, FVector(1.6f * S)));
			Crown->AddInstance(FTransform(Yaw + FRotator(0.f, 80.f, 0.f), Base + Yaw.RotateVector(FVector(-60.f, -60.f, 450.f)) * S, FVector(1.4f * S)));
		}
		else
		{
			// Sapin low poly : trois étages de cônes à facettes
			Pines->AddInstance(FTransform(Yaw, Base + FVector(0, 0, 300.f * S), FVector(2.6f * S, 2.6f * S, 2.4f * S)));
			Pines->AddInstance(FTransform(Yaw + FRotator(0.f, 25.f, 0.f), Base + FVector(0, 0, 440.f * S), FVector(2.0f * S, 2.0f * S, 2.0f * S)));
			Pines->AddInstance(FTransform(Yaw + FRotator(0.f, 50.f, 0.f), Base + FVector(0, 0, 570.f * S), FVector(1.3f * S, 1.3f * S, 1.6f * S)));
		}
	}

	// Rochers et buissons à facettes
	int32 Extras = 0;
	for (int32 Try = 0; Try < 1500 && Extras < 160; ++Try)
	{
		const FVector2D P(Rand.FRandRange(-12000.f, 23000.f), Rand.FRandRange(-12000.f, 12000.f));
		if (!IsFreeSpot(P, -150.f))
		{
			continue;
		}
		++Extras;
		const FRotator Rot(Rand.FRandRange(-12.f, 12.f), Rand.FRandRange(0.f, 360.f), Rand.FRandRange(-12.f, 12.f));
		if (Rand.FRand() < 0.4f)
		{
			const float S = Rand.FRandRange(0.6f, 1.8f);
			Rocks->AddInstance(FTransform(Rot, FVector(P.X, P.Y, 15.f * S), FVector(1.3f * S, 1.f * S, 0.7f * S)));
		}
		else
		{
			const float S = Rand.FRandRange(0.7f, 1.3f);
			Bushes->AddInstance(FTransform(Rot, FVector(P.X, P.Y, 35.f * S), FVector(1.4f * S, 1.2f * S, 0.9f * S)));
		}
	}
}

void ALivreurWorldBuilder::BuildDistrict(int32 District)
{
	using namespace LivreurStatics;
	const FLinearColor Asphalt = LivreurData::SRGB(55, 55, 60);
	const FLinearColor Sidewalk = LivreurData::SRGB(175, 172, 165);
	const float W = LivreurLayout::RoadWidth();
	const float HalfW = W * 0.5f;

	UInstancedStaticMeshComponent* Dashes = MakeInstanced(EShape::Cube, FLinearColor(0.9f, 0.9f, 0.85f), false);
	UInstancedStaticMeshComponent* Poles = MakeInstanced(EShape::Cylindre, LivreurData::SRGB(60, 62, 70), false);
	UInstancedStaticMeshComponent* Lamps = MakeInstanced(EShape::Cube, LivreurData::SRGB(255, 245, 210), false);

	auto IsNearDriveway = [](const FVector2D& P)
	{
		for (const FHouseDef& H : LivreurData::GetHouses())
		{
			if (FVector2D::Distance(P, FVector2D(H.Location)) < FMath::Max(H.Depth, H.Width) * 0.5f + 1500.f)
			{
				const FVector Front = FTransform(FRotator(0.f, H.Yaw, 0.f), H.Location).TransformPosition(FVector(H.Depth * 0.5f + 900.f, 0, 0));
				if (FVector2D::Distance(P, FVector2D(Front)) < 1100.f) { return true; }
			}
		}
		return FMath::Abs(P.X) < 1800.f && P.Y < 0.f; // devant le dépôt
	};

	int32 RoadIndex = 0;
	for (const FLivreurRoad& R : LivreurLayout::GetRoads())
	{
		++RoadIndex;
		if (R.District != District) { continue; }
		const bool bH = WbIsHorizontal(R);
		const float Fixed = bH ? R.A.Y : R.A.X;
		const float Min = bH ? FMath::Min(R.A.X, R.B.X) : FMath::Min(R.A.Y, R.B.Y);
		const float Max = bH ? FMath::Max(R.A.X, R.B.X) : FMath::Max(R.A.Y, R.B.Y);
		auto At = [bH, Fixed](float Along, float Across, float Z) { return bH ? FVector(Along, Fixed + Across, Z) : FVector(Fixed + Across, Along, Z); };
		auto Size = [bH](float Along, float Across, float Z) { return bH ? FVector(Along, Across, Z) : FVector(Across, Along, Z); };
		const TArray<float> Cross = WbCrossings(R);

		// Chaussée (chaque route à une hauteur légèrement différente pour éviter le scintillement)
		AddShape(this, SceneRoot, EShape::Cube, At((Min + Max) * 0.5f, 0.f, 1.f + RoadIndex * 0.12f), Size(Max - Min, W, 2.f), Asphalt);

		// Trottoirs coupés aux carrefours
		TArray<FVector2D> Gaps;
		for (float C : Cross) { Gaps.Add(FVector2D(C - HalfW, C + HalfW)); }
		Gaps.Sort([](const FVector2D& L, const FVector2D& Rt) { return L.X < Rt.X; });
		float Cursor = Min;
		auto AddWalk = [&](float From, float To)
		{
			if (To - From < 50.f) { return; }
			for (float Sign : { -1.f, 1.f })
			{
				AddShape(this, SceneRoot, EShape::Cube, At((From + To) * 0.5f, Sign * (HalfW + WbSidewalk * 0.5f), 2.f), Size(To - From, WbSidewalk, 4.f), Sidewalk);
			}
		};
		for (const FVector2D& G : Gaps)
		{
			AddWalk(Cursor, FMath::Min(G.X, Max));
			Cursor = FMath::Max(Cursor, G.Y);
		}
		AddWalk(Cursor, Max);

		// Marquages au sol
		for (float A = Min + 200.f; A < Max; A += 600.f)
		{
			bool bNearCross = false;
			for (float C : Cross) { bNearCross |= FMath::Abs(A - C) < W * 0.6f; }
			if (bNearCross) { continue; }
			Dashes->AddInstance(FTransform(FRotator::ZeroRotator, At(A, 0.f, 2.6f + RoadIndex * 0.12f), Size(3.f, 0.15f, 0.01f)));
		}

		// Lampadaires
		for (float A = Min + 500.f; A < Max; A += 1600.f)
		{
			bool bNearCross = false;
			for (float C : Cross) { bNearCross |= FMath::Abs(A - C) < 1000.f; }
			for (float Sign : { -1.f, 1.f })
			{
				const FVector P = At(A, Sign * (HalfW + 180.f), 300.f);
				if (bNearCross || IsNearDriveway(FVector2D(P))) { continue; }
				Poles->AddInstance(FTransform(FRotator::ZeroRotator, P, FVector(0.12f, 0.12f, 6.f)));
				Lamps->AddInstance(FTransform(FRotator::ZeroRotator, At(A, Sign * (HalfW + 120.f), 600.f), Size(0.9f, 0.4f, 0.12f)));
			}
		}
	}

	// Mobilier urbain
	FRandomStream FurnitureRand(900 + District * 31);
	for (int32 i = 0; i < LivreurLayout::GetRoads().Num(); ++i)
	{
		if (LivreurLayout::GetRoads()[i].District == District)
		{
			BuildStreetFurniture(i, FurnitureRand);
		}
	}
	if (District == 0)
	{
		BuildPark();
	}

	// Haies devant les maisons du quartier
	UInstancedStaticMeshComponent* Bushes = MakeInstanced(EShape::Sphere, LivreurData::SRGB(70, 135, 60), false);
	for (const FHouseDef& H : LivreurData::GetHouses())
	{
		if (H.District != District) { continue; }
		const FTransform T(FRotator(0.f, H.Yaw, 0.f), H.Location);
		for (float Y = -H.Width * 0.5f; Y <= H.Width * 0.5f; Y += 120.f)
		{
			if (FMath::Abs(Y) < 350.f) { continue; }
			Bushes->AddInstance(FTransform(FRotator::ZeroRotator, T.TransformPosition(FVector(H.Depth * 0.5f + 80.f, Y, 35.f)), FVector(1.1f, 1.1f, 0.8f)));
		}
	}

	if (District == 0)
	{
		// Passage piéton devant le dépôt
		for (int32 i = 0; i < 7; ++i)
		{
			Dashes->AddInstance(FTransform(FRotator::ZeroRotator, FVector(-1200.f, -480.f + i * 160.f, 2.7f), FVector(3.5f, 0.8f, 0.01f)));
		}
	}

	// Panneaux de rues
	struct FStreetSign { int32 District; FVector Loc; float Yaw; const TCHAR* Text; };
	const FStreetSign Signs[] = {
		{ 0, FVector(3000.f, 900.f, 0.f), -90.f, TEXT("Rue du Tournevis") },
		{ 0, FVector(14000.f, -900.f, 0.f), 90.f, TEXT("Avenue de la Clé Allen") },
		{ 0, FVector(12400.f, 4000.f, 0.f), 180.f, TEXT("Allée des Chevilles") },
		{ 0, FVector(10600.f, -4000.f, 0.f), 0.f, TEXT("Allée des Chevilles") },
		{ 0, FVector(12400.f, -7600.f, 0.f), 180.f, TEXT("Boulevard du Carton") },
		{ 0, FVector(-2500.f, -900.f, 0.f), 90.f, TEXT("Dépôt Meubl'Express") },
		{ 1, FVector(3500.f, 9900.f, 0.f), -90.f, TEXT("Rue des Vis") },
		{ 1, FVector(10200.f, 8100.f, 0.f), 90.f, TEXT("Quartier des Vis") },
		{ 2, FVector(16000.f, -9900.f, 0.f), 90.f, TEXT("Zone du Boulon") },
		{ 3, FVector(16000.f, 9900.f, 0.f), -90.f, TEXT("Les Hauts de Charnière") },
	};
	for (const FStreetSign& S : Signs)
	{
		if (S.District != District) { continue; }
		const FRotator R(0.f, S.Yaw, 0.f);
		AddShape(this, SceneRoot, EShape::Cylindre, S.Loc + FVector(0, 0, 150.f), FVector(8, 8, 300), LivreurData::SRGB(60, 62, 70), false);
		AddShape(this, SceneRoot, EShape::Cube, S.Loc + FVector(0, 0, 300.f), FVector(4, 320, 50), LivreurData::SRGB(30, 80, 160), false, R);
		AddText(this, SceneRoot, S.Text, S.Loc + FVector(0, 0, 300.f) + R.Vector() * 3.f, R, 24.f, FColor::White);
		AddText(this, SceneRoot, S.Text, S.Loc + FVector(0, 0, 300.f) - R.Vector() * 3.f, R + FRotator(0, 180, 0), 24.f, FColor::White);
	}

	// Habitants, circulation et oiseaux du quartier
	LivreurAmbience::SpawnDistrict(GetWorld(), District);
}

void ALivreurWorldBuilder::AddBench(const FTransform& T, FRandomStream& Rand, float SitterChance)
{
	using namespace LivreurStatics;
	const FLinearColor Wood = LivreurData::SRGB(150, 100, 55);
	const FLinearColor Metal = LivreurData::SRGB(45, 50, 55);
	const FRotator Rot = T.Rotator();
	AddShape(this, SceneRoot, EShape::Cube, T.TransformPosition(FVector(0.f, 0.f, 45.f)), FVector(50.f, 160.f, 8.f), Wood, true, Rot);
	AddShape(this, SceneRoot, EShape::Cube, T.TransformPosition(FVector(-24.f, 0.f, 75.f)), FVector(8.f, 160.f, 40.f), Wood, false, Rot);
	AddShape(this, SceneRoot, EShape::Cube, T.TransformPosition(FVector(0.f, -70.f, 22.f)), FVector(44.f, 8.f, 44.f), Metal, false, Rot);
	AddShape(this, SceneRoot, EShape::Cube, T.TransformPosition(FVector(0.f, 70.f, 22.f)), FVector(44.f, 8.f, 44.f), Metal, false, Rot);
	if (Rand.FRand() < SitterChance)
	{
		const FTransform Seat(Rot, T.TransformPosition(FVector(0.f, Rand.FRandRange(-40.f, 40.f), 0.f)));
		LivreurAmbience::SpawnSitter(GetWorld(), Seat, Rand.RandRange(1, 1000000));
	}
}

void ALivreurWorldBuilder::BuildStreetFurniture(int32 RoadIndex, FRandomStream& Rand)
{
	using namespace LivreurStatics;
	const FLivreurRoad& R = LivreurLayout::GetRoads()[RoadIndex];
	const bool bH = WbIsHorizontal(R);
	const float Fixed = bH ? R.A.Y : R.A.X;
	const float Min = bH ? FMath::Min(R.A.X, R.B.X) : FMath::Min(R.A.Y, R.B.Y);
	const float Max = bH ? FMath::Max(R.A.X, R.B.X) : FMath::Max(R.A.Y, R.B.Y);
	const float HalfW = LivreurLayout::RoadWidth() * 0.5f;
	const TArray<float> Cross = WbCrossings(R);
	auto At = [bH, Fixed](float Along, float Across, float Z) { return bH ? FVector(Along, Fixed + Across, Z) : FVector(Fixed + Across, Along, Z); };

	const FLinearColor BinColor = LivreurData::SRGB(40, 95, 60);
	const FLinearColor Planter = LivreurData::SRGB(160, 150, 140);
	const FLinearColor Leaves = LivreurData::SRGB(70, 140, 60);
	const FLinearColor Flowers[] = { LivreurData::SRGB(230, 60, 80), LivreurData::SRGB(250, 210, 40), LivreurData::SRGB(240, 240, 250), LivreurData::SRGB(170, 90, 200) };

	for (float A = Min + 1300.f; A < Max - 600.f; A += Rand.FRandRange(1900.f, 2700.f))
	{
		bool bNearCross = false;
		for (float C : Cross) { bNearCross |= FMath::Abs(A - C) < HalfW + 600.f; }
		if (bNearCross) { continue; }
		for (float Sign : { -1.f, 1.f })
		{
			const FVector P = At(A, Sign * (HalfW + 215.f), 3.f);
			// Pas devant le dépôt ni dans les allées des maisons
			if (FMath::Abs(P.X) < 2000.f && P.Y < 0.f && P.Y > -1700.f) { continue; }
			bool bDriveway = false;
			for (const FHouseDef& H : LivreurData::GetHouses())
			{
				const FVector Front = FTransform(FRotator(0.f, H.Yaw, 0.f), H.Location).TransformPosition(FVector(H.Depth * 0.5f + 900.f, 0, 0));
				bDriveway |= FVector2D::Distance(FVector2D(P), FVector2D(Front)) < 900.f;
			}
			if (bDriveway) { continue; }

			// Le banc regarde la route
			const FVector Facing = bH ? FVector(0.f, -Sign, 0.f) : FVector(-Sign, 0.f, 0.f);
			const FTransform T(Facing.Rotation(), P);
			const float Roll = Rand.FRand();
			if (Roll < 0.55f)
			{
				AddBench(T, Rand, 0.3f);
				AddShape(this, SceneRoot, EShape::Cylindre, T.TransformPosition(FVector(0.f, 130.f, 45.f)), FVector(42.f, 42.f, 90.f), BinColor, true);
			}
			else if (Roll < 0.85f)
			{
				// Jardinière fleurie
				AddShape(this, SceneRoot, EShape::Cube, T.TransformPosition(FVector(0.f, 0.f, 22.f)), FVector(60.f, 160.f, 44.f), Planter, true, T.Rotator());
				for (int32 k = -1; k <= 1; ++k)
				{
					AddShape(this, SceneRoot, EShape::Sphere, T.TransformPosition(FVector(0.f, k * 50.f, 55.f)), FVector(55.f, 55.f, 40.f), Leaves, false);
					AddShape(this, SceneRoot, EShape::Sphere, T.TransformPosition(FVector(8.f, k * 50.f + 10.f, 74.f)), FVector(16.f, 16.f, 16.f), Flowers[Rand.RandRange(0, 3)], false);
				}
			}
			else
			{
				// Arrêt de bus ou boîte aux lettres
				AddShape(this, SceneRoot, EShape::Cube, T.TransformPosition(FVector(-40.f, 0.f, 125.f)), FVector(6.f, 260.f, 250.f), LivreurData::SRGB(150, 190, 220), false, T.Rotator());
				AddShape(this, SceneRoot, EShape::Cube, T.TransformPosition(FVector(-10.f, 0.f, 255.f)), FVector(80.f, 280.f, 10.f), LivreurData::SRGB(60, 65, 75), false, T.Rotator());
				AddBench(T, Rand, 0.45f);
				AddText(this, SceneRoot, TEXT("BUS 7"), T.TransformPosition(FVector(-36.f, 0.f, 215.f)), T.Rotator(), 30.f, FColor(30, 30, 30));
			}
		}
	}
}

void ALivreurWorldBuilder::BuildPark()
{
	using namespace LivreurStatics;
	// Cherche un terrain libre près du centre-ville
	FVector2D Spot(FLT_MAX, FLT_MAX);
	for (float X = 3000.f; X <= 10000.f && Spot.X == FLT_MAX; X += 500.f)
	{
		for (float Y : { 3500.f, -3500.f, 4500.f, -4500.f, 5500.f, -5500.f })
		{
			if (IsFreeSpot(FVector2D(X, Y), 700.f)) { Spot = FVector2D(X, Y); break; }
		}
	}
	if (Spot.X == FLT_MAX)
	{
		return;
	}
	bHasPark = true;
	ParkCenter = Spot;
	const FVector C(Spot.X, Spot.Y, 0.f);
	const FLinearColor Stone = LivreurData::SRGB(190, 185, 175);
	const FLinearColor Water = LivreurData::SRGB(70, 150, 220);
	const FLinearColor Path = LivreurData::SRGB(205, 190, 150);

	// Pelouse, allées et fontaine
	AddShape(this, SceneRoot, EShape::Cylindre, C + FVector(0, 0, 1.f), FVector(2600.f, 2600.f, 2.f), LivreurData::SRGB(110, 165, 80), false);
	AddShape(this, SceneRoot, EShape::Cube, C + FVector(0, 0, 2.5f), FVector(2500.f, 220.f, 2.f), Path, false);
	AddShape(this, SceneRoot, EShape::Cube, C + FVector(0, 0, 2.6f), FVector(220.f, 2500.f, 2.f), Path, false);
	AddShape(this, SceneRoot, EShape::Cylindre, C + FVector(0, 0, 30.f), FVector(560.f, 560.f, 60.f), Stone, true);
	AddShape(this, SceneRoot, EShape::Cylindre, C + FVector(0, 0, 58.f), FVector(520.f, 520.f, 6.f), Water, false);
	AddShape(this, SceneRoot, EShape::Cylindre, C + FVector(0, 0, 130.f), FVector(50.f, 50.f, 160.f), Stone, true);
	AddShape(this, SceneRoot, EShape::Cylindre, C + FVector(0, 0, 210.f), FVector(200.f, 200.f, 24.f), Stone, false);
	AddShape(this, SceneRoot, EShape::Cylindre, C + FVector(0, 0, 224.f), FVector(180.f, 180.f, 4.f), Water, false);
	AddShape(this, SceneRoot, EShape::Cone, C + FVector(0, 0, 265.f), FVector(40.f, 40.f, 80.f), Water, false);
	AddText(this, SceneRoot, TEXT("Square de la Cheville"), C + FVector(0, -1250.f, 160.f), FRotator(0.f, -90.f, 0.f), 40.f, FColor(40, 60, 40));
	AddShape(this, SceneRoot, EShape::Cube, C + FVector(0, -1252.f, 140.f), FVector(500.f, 6.f, 80.f), LivreurData::SRGB(235, 225, 200), false);

	// Bancs autour de la fontaine
	FRandomStream Rand(321);
	for (int32 i = 0; i < 4; ++i)
	{
		const float Yaw = 45.f + i * 90.f;
		const FVector Dir = FRotator(0.f, Yaw, 0.f).Vector();
		AddBench(FTransform((-Dir).Rotation(), C + Dir * 720.f), Rand, 0.6f);
	}
	// Arbres et massifs de fleurs
	for (int32 i = 0; i < 6; ++i)
	{
		const FVector Dir = FRotator(0.f, i * 60.f + 15.f, 0.f).Vector();
		const FVector P = C + Dir * Rand.FRandRange(1000.f, 1200.f);
		AddShape(this, SceneRoot, EShape::Cylindre, P + FVector(0, 0, 150.f), FVector(35.f, 35.f, 300.f), LivreurData::SRGB(100, 70, 45), true);
		AddShape(this, SceneRoot, EShape::Sphere, P + FVector(0, 0, 360.f), FVector(260.f, 260.f, 230.f), LivreurData::SRGB(70, 130, 55), false);
		const FVector Bed = C + FRotator(0.f, i * 60.f + 45.f, 0.f).Vector() * 450.f;
		AddShape(this, SceneRoot, EShape::Sphere, Bed + FVector(0, 0, 10.f), FVector(160.f, 160.f, 40.f), LivreurData::SRGB(60, 120, 50), false);
		for (int32 k = 0; k < 5; ++k)
		{
			const FVector F = Bed + FVector(Rand.FRandRange(-55.f, 55.f), Rand.FRandRange(-55.f, 55.f), 30.f);
			static const uint8 Cols[4][3] = { { 230, 60, 80 }, { 250, 210, 40 }, { 245, 245, 250 }, { 170, 90, 200 } };
			const int32 Ci = Rand.RandRange(0, 3);
			AddShape(this, SceneRoot, EShape::Sphere, F, FVector(20.f, 20.f, 20.f), LivreurData::SRGB(Cols[Ci][0], Cols[Ci][1], Cols[Ci][2]), false);
		}
	}
}
