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
	Sun->SetRelativeRotation(FRotator(-42.f, 35.f, 0.f));
	Sun->SetIntensity(9.f);
	Sun->bAtmosphereSunLight = true;
	Sun->SetCastShadows(true);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(SceneRoot);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->Intensity = 1.2f;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(SceneRoot);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(SceneRoot);
	Fog->SetFogDensity(0.006f);
}

void ALivreurWorldBuilder::BeginPlay()
{
	Super::BeginPlay();
	BuildGround();
	BuildDistrict(0);
	BuiltDistricts = 1;
	BuildVegetation();
}

void ALivreurWorldBuilder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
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
	// Collines lointaines décoratives
	FRandomStream Rand(77);
	for (int32 i = 0; i < 18; ++i)
	{
		const float Angle = i * (2.f * PI / 18.f);
		const float R = WbWorldHalf - 1500.f;
		const FVector P(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, -400.f);
		const float S = Rand.FRandRange(3000.f, 6000.f);
		AddShape(this, SceneRoot, EShape::Sphere, P, FVector(S, S, Rand.FRandRange(1500.f, 3000.f)), LivreurData::SRGB(80, 125, 60), false);
	}
}

bool ALivreurWorldBuilder::IsFreeSpot(const FVector2D& P, float Margin) const
{
	// Toutes les routes et maisons, y compris celles des quartiers pas encore débloqués.
	for (const FLivreurRoad& R : LivreurLayout::GetRoads())
	{
		if (WbDistToRoad(P, R) < LivreurLayout::RoadWidth() * 0.5f + 300.f + Margin) { return false; }
	}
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
		if (Rand.FRand() < 0.5f)
		{
			Leaves->AddInstance(FTransform(FRotator::ZeroRotator, Base + FVector(0, 0, 360.f * S), FVector(2.6f * S, 2.6f * S, 2.4f * S)));
		}
		else
		{
			Pines->AddInstance(FTransform(FRotator::ZeroRotator, Base + FVector(0, 0, 420.f * S), FVector(2.4f * S, 2.4f * S, 4.5f * S)));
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
}
