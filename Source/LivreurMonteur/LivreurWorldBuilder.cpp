#include "LivreurWorldBuilder.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"

namespace
{
	const float WbMainRoadY = 0.f;
	const float WbMainRoadX0 = -4000.f;
	const float WbMainRoadX1 = 21000.f;
	const float WbCrossRoadX = 11500.f;
	const float WbCrossRoadY0 = -9500.f;
	const float WbCrossRoadY1 = 9500.f;
	const float WbRoadWidth = 1200.f;
	const float WbWorldHalf = 25000.f;
}

ALivreurWorldBuilder::ALivreurWorldBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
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
	BuildRoads();
	BuildStreetProps();
	BuildVegetation();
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

void ALivreurWorldBuilder::BuildRoads()
{
	using namespace LivreurStatics;
	const FLinearColor Asphalt = LivreurData::SRGB(55, 55, 60);
	const FLinearColor Sidewalk = LivreurData::SRGB(175, 172, 165);
	const float SW = 250.f;

	// Route principale (axe X) et route transversale (axe Y)
	AddShape(this, SceneRoot, EShape::Cube, FVector((WbMainRoadX0 + WbMainRoadX1) * 0.5f, WbMainRoadY, 1.f), FVector(WbMainRoadX1 - WbMainRoadX0, WbRoadWidth, 2.f), Asphalt);
	AddShape(this, SceneRoot, EShape::Cube, FVector(WbCrossRoadX, (WbCrossRoadY0 + WbCrossRoadY1) * 0.5f, 1.2f), FVector(WbRoadWidth, WbCrossRoadY1 - WbCrossRoadY0, 2.f), Asphalt);

	// Trottoirs (très bas pour que le camion puisse monter sur les allées)
	for (float Sign : { -1.f, 1.f })
	{
		AddShape(this, SceneRoot, EShape::Cube, FVector((WbMainRoadX0 + WbMainRoadX1) * 0.5f, Sign * (WbRoadWidth * 0.5f + SW * 0.5f), 2.f),
			FVector(WbMainRoadX1 - WbMainRoadX0, SW, 4.f), Sidewalk);
		AddShape(this, SceneRoot, EShape::Cube, FVector(WbCrossRoadX + Sign * (WbRoadWidth * 0.5f + SW * 0.5f), (WbCrossRoadY0 + WbCrossRoadY1) * 0.5f, 2.f),
			FVector(SW, WbCrossRoadY1 - WbCrossRoadY0, 4.f), Sidewalk);
	}

	// Marquages au sol
	UInstancedStaticMeshComponent* Dashes = MakeInstanced(EShape::Cube, FLinearColor(0.9f, 0.9f, 0.85f), false);
	for (float X = WbMainRoadX0 + 200.f; X < WbMainRoadX1; X += 600.f)
	{
		if (FMath::Abs(X - WbCrossRoadX) < WbRoadWidth * 0.6f) { continue; }
		Dashes->AddInstance(FTransform(FRotator::ZeroRotator, FVector(X, WbMainRoadY, 2.6f), FVector(3.f, 0.15f, 0.01f)));
	}
	for (float Y = WbCrossRoadY0 + 200.f; Y < WbCrossRoadY1; Y += 600.f)
	{
		if (FMath::Abs(Y - WbMainRoadY) < WbRoadWidth * 0.6f) { continue; }
		Dashes->AddInstance(FTransform(FRotator::ZeroRotator, FVector(WbCrossRoadX, Y, 2.8f), FVector(0.15f, 3.f, 0.01f)));
	}
	// Passage piéton devant le dépôt
	for (int32 i = 0; i < 7; ++i)
	{
		Dashes->AddInstance(FTransform(FRotator::ZeroRotator, FVector(-1200.f + i * 0.f, -480.f + i * 160.f, 2.7f), FVector(3.5f, 0.8f, 0.01f)));
	}
}

bool ALivreurWorldBuilder::IsFreeSpot(const FVector2D& P, float Margin) const
{
	if (FMath::Abs(P.Y - WbMainRoadY) < WbRoadWidth * 0.5f + 300.f + Margin && P.X > WbMainRoadX0 - 200.f && P.X < WbMainRoadX1 + 200.f) { return false; }
	if (FMath::Abs(P.X - WbCrossRoadX) < WbRoadWidth * 0.5f + 300.f + Margin && P.Y > WbCrossRoadY0 - 200.f && P.Y < WbCrossRoadY1 + 200.f) { return false; }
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
	UInstancedStaticMeshComponent* Bushes = MakeInstanced(EShape::Sphere, LivreurData::SRGB(70, 135, 60), false);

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
	// Haies devant les maisons
	for (const FHouseDef& H : LivreurData::GetHouses())
	{
		const FTransform T(FRotator(0.f, H.Yaw, 0.f), H.Location);
		for (float Y = -H.Width * 0.5f; Y <= H.Width * 0.5f; Y += 120.f)
		{
			if (FMath::Abs(Y) < 350.f) { continue; }
			Bushes->AddInstance(FTransform(FRotator::ZeroRotator, T.TransformPosition(FVector(H.Depth * 0.5f + 80.f, Y, 35.f)), FVector(1.1f, 1.1f, 0.8f)));
		}
	}
}

void ALivreurWorldBuilder::BuildStreetProps()
{
	using namespace LivreurStatics;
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

	for (float X = WbMainRoadX0 + 500.f; X < WbMainRoadX1; X += 1600.f)
	{
		for (float Sign : { -1.f, 1.f })
		{
			const FVector2D P(X, Sign * (WbRoadWidth * 0.5f + 180.f));
			if (FMath::Abs(X - WbCrossRoadX) < 1000.f || IsNearDriveway(P)) { continue; }
			Poles->AddInstance(FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y, 300.f), FVector(0.12f, 0.12f, 6.f)));
			Lamps->AddInstance(FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y - Sign * 60.f, 600.f), FVector(0.9f, 0.4f, 0.12f)));
		}
	}

	// Panneaux de rues
	struct FStreetSign { FVector Loc; float Yaw; const TCHAR* Text; };
	const FStreetSign Signs[] = {
		{ FVector(3000.f, 900.f, 0.f), -90.f, TEXT("Rue du Tournevis") },
		{ FVector(14000.f, -900.f, 0.f), 90.f, TEXT("Avenue de la Clé Allen") },
		{ FVector(12400.f, 4000.f, 0.f), 180.f, TEXT("Allée des Chevilles") },
		{ FVector(10600.f, -4000.f, 0.f), 0.f, TEXT("Allée des Chevilles") },
		{ FVector(12400.f, -7600.f, 0.f), 180.f, TEXT("Boulevard du Carton") },
		{ FVector(-2500.f, -900.f, 0.f), 90.f, TEXT("Dépôt Meubl'Express") },
	};
	for (const FStreetSign& S : Signs)
	{
		const FRotator R(0.f, S.Yaw, 0.f);
		AddShape(this, SceneRoot, EShape::Cylindre, S.Loc + FVector(0, 0, 150.f), FVector(8, 8, 300), LivreurData::SRGB(60, 62, 70), false);
		AddShape(this, SceneRoot, EShape::Cube, S.Loc + FVector(0, 0, 300.f), FVector(4, 320, 50), LivreurData::SRGB(30, 80, 160), false, R);
		AddText(this, SceneRoot, S.Text, S.Loc + FVector(0, 0, 300.f) + R.Vector() * 3.f, R, 24.f, FColor::White);
		AddText(this, SceneRoot, S.Text, S.Loc + FVector(0, 0, 300.f) - R.Vector() * 3.f, R + FRotator(0, 180, 0), 24.f, FColor::White);
	}
}
