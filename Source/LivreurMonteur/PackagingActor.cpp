#include "PackagingActor.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"

APackagingActor::APackagingActor()
{
	Flat1 = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flat1"));
	Flat1->SetupAttachment(Base);
	Flat2 = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flat2"));
	Flat2->SetupAttachment(Base);
	Foam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Foam"));
	Foam->SetupAttachment(Base);
	LivreurStatics::ConfigureShape(Flat1, EShape::Cube, FVector(0, 0, 3), FVector(80, 62, 6));
	LivreurStatics::ConfigureShape(Flat2, EShape::Cube, FVector(4, -3, 9), FVector(72, 56, 6), FRotator(0, 12, 0));
	LivreurStatics::ConfigureShape(Foam, EShape::Cube, FVector(-10, 8, 15), FVector(30, 20, 8), FRotator(0, -20, 0));
}

void APackagingActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APackagingActor, Kind);
}

void APackagingActor::BeginPlay()
{
	ApplyKindLook();
	Super::BeginPlay();
}

void APackagingActor::OnRep_Kind()
{
	ApplyKindLook();
}

void APackagingActor::ApplyKindLook()
{
	using namespace LivreurStatics;
	if (Kind == EPackagingKind::Plastique)
	{
		// Film à bulles roulé, sachet et calages en polystyrène
		ConfigureShape(Flat1, EShape::Cylindre, FVector(0, 0, 14), FVector(28, 28, 70), FRotator(90, 0, 0));
		ConfigureShape(Flat2, EShape::Sphere, FVector(14, 26, 12), FVector(40, 30, 24));
		ConfigureShape(Foam, EShape::Cube, FVector(-16, -24, 8), FVector(34, 22, 16), FRotator(0, -20, 0));
		SetColor(Flat1, LivreurData::SRGB(190, 225, 245));
		SetColor(Flat2, LivreurData::SRGB(250, 215, 40));
		SetColor(Foam, LivreurData::SRGB(245, 245, 245));
	}
	else
	{
		// Cartons aplatis et ficelés
		ConfigureShape(Flat1, EShape::Cube, FVector(0, 0, 3), FVector(80, 62, 6));
		ConfigureShape(Flat2, EShape::Cube, FVector(4, -3, 9), FVector(72, 56, 6), FRotator(0, 12, 0));
		ConfigureShape(Foam, EShape::Cube, FVector(0, 0, 12.5f), FVector(4, 64, 1), FRotator(0, 12, 0));
		SetColor(Flat1, LivreurData::SRGB(180, 138, 88));
		SetColor(Flat2, LivreurData::SRGB(160, 120, 76));
		SetColor(Foam, LivreurData::SRGB(235, 225, 200));
	}
}

FText APackagingActor::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	return FText::FromString(Kind == EPackagingKind::Plastique
		? TEXT("Emballages PLASTIQUE (film, polystyrène) — benne jaune du dépôt")
		: TEXT("Cartons vides — benne bleue CARTON du dépôt"));
}
