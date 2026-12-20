#include "PackagingActor.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/StaticMeshComponent.h"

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

void APackagingActor::BeginPlay()
{
	Super::BeginPlay();
	LivreurStatics::SetColor(Flat1, LivreurData::SRGB(180, 138, 88));
	LivreurStatics::SetColor(Flat2, LivreurData::SRGB(160, 120, 76));
	LivreurStatics::SetColor(Foam, LivreurData::SRGB(245, 245, 245));
}

FText APackagingActor::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	return FText::FromString(TEXT("Emballages vides — à jeter au recyclage du dépôt (ou à ranger dans le camion)"));
}
