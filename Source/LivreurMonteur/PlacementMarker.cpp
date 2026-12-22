#include "PlacementMarker.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"

APlacementMarker::APlacementMarker()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f); // l'état change rarement (ForceNetUpdate à chaque changement)

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	auto Make = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(SceneRoot);
		C->SetStaticMesh(LivreurStatics::GetShapeMesh(EShape::Cube));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		return C;
	};
	EdgeFront = Make(TEXT("EdgeFront"));
	EdgeBack = Make(TEXT("EdgeBack"));
	EdgeLeft = Make(TEXT("EdgeLeft"));
	EdgeRight = Make(TEXT("EdgeRight"));
	Arrow = Make(TEXT("Arrow"));
	Arrow->SetStaticMesh(LivreurStatics::GetShapeMesh(EShape::Cone));

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(SceneRoot);
	LivreurStatics::SetupText(Label, 12.f, FColor::White);
}

void APlacementMarker::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APlacementMarker, FurnitureId);
	DOREPLIFETIME(APlacementMarker, ContractId);
	DOREPLIFETIME(APlacementMarker, bStrict);
	DOREPLIFETIME(APlacementMarker, bFilled);
}

void APlacementMarker::InitMarker(int32 InContractId, FName InFurnitureId, bool bInStrict)
{
	ContractId = InContractId;
	FurnitureId = InFurnitureId;
	bStrict = bInStrict;
}

void APlacementMarker::BeginPlay()
{
	Super::BeginPlay();
	UpdateVisual();
}

void APlacementMarker::SetFilled(bool bInFilled)
{
	bFilled = bInFilled;
	UpdateVisual();
	ForceNetUpdate();
}

void APlacementMarker::OnRep_Setup()
{
	UpdateVisual();
}

void APlacementMarker::UpdateVisual()
{
	const FFurnitureDef* Def = LivreurData::FindFurniture(FurnitureId);
	const FVector E = Def ? Def->HalfExtent : FVector(50.f);
	const float T = 4.f;
	const float Z = 7.f; // juste au-dessus du plancher des maisons (5 cm)
	LivreurStatics::ConfigureShape(EdgeFront, EShape::Cube, FVector(E.X, 0, Z), FVector(T, E.Y * 2.f + T, 1.f));
	LivreurStatics::ConfigureShape(EdgeBack, EShape::Cube, FVector(-E.X, 0, Z), FVector(T, E.Y * 2.f + T, 1.f));
	LivreurStatics::ConfigureShape(EdgeLeft, EShape::Cube, FVector(0, -E.Y, Z), FVector(E.X * 2.f, T, 1.f));
	LivreurStatics::ConfigureShape(EdgeRight, EShape::Cube, FVector(0, E.Y, Z), FVector(E.X * 2.f, T, 1.f));
	// Cône couché pointant vers +X (l'avant du meuble)
	LivreurStatics::ConfigureShape(Arrow, EShape::Cone, FVector(E.X + 18.f, 0, Z + 4.f), FVector(16.f, 16.f, 22.f), FRotator(-90.f, 0.f, 0.f));

	const FLinearColor Color = bStrict ? LivreurData::SRGB(255, 140, 0) : LivreurData::SRGB(60, 230, 90);
	for (UStaticMeshComponent* C : { EdgeFront.Get(), EdgeBack.Get(), EdgeLeft.Get(), EdgeRight.Get(), Arrow.Get() })
	{
		LivreurStatics::SetColor(C, Color);
		C->SetVisibility(!bFilled);
	}
	LivreurStatics::SetText3D(Label, FString::Printf(TEXT("%s%s"), Def ? *Def->Name : TEXT("?"),
		bStrict ? TEXT("\n(placement précis exigé)") : TEXT("")));
	Label->SetRelativeLocationAndRotation(FVector(0.f, 0.f, 25.f), FRotator(90.f, 0.f, 0.f));
	Label->SetVisibility(!bFilled);
}
