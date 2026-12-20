#include "Dumpster.h"
#include "LivreurCharacter.h"
#include "LivreurGameMode.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "PackagingActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

ADumpster::ADumpster()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	Bin = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bin"));
	Bin->SetupAttachment(SceneRoot);
	LivreurStatics::ConfigureShape(Bin, EShape::Cube, FVector(0, 0, 60), FVector(130, 200, 120));
	Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(SceneRoot);
	LivreurStatics::ConfigureShape(Lid, EShape::Cube, FVector(-10, 0, 128), FVector(136, 206, 8), FRotator(-10, 0, 0));
}

void ADumpster::BeginPlay()
{
	Super::BeginPlay();
	LivreurStatics::SetColor(Bin, LivreurData::SRGB(40, 130, 60));
	LivreurStatics::SetColor(Lid, LivreurData::SRGB(30, 100, 45));
	LivreurStatics::AddText(this, SceneRoot, TEXT("RECYCLAGE\nCARTONS"), FVector(66, 0, 70), FRotator::ZeroRotator, 26.f, FColor::White);
}

FText ADumpster::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	if (By && Cast<APackagingActor>(By->GetCarried()))
	{
		return FText::FromString(TEXT("E : Jeter les emballages au recyclage (+5 €)"));
	}
	return FText::GetEmpty();
}

FText ADumpster::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	return FText::FromString(TEXT("Benne de recyclage — rapportez-y les emballages des clients"));
}

void ADumpster::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	if (!By)
	{
		return;
	}
	if (APackagingActor* Pack = Cast<APackagingActor>(By->GetCarried()))
	{
		By->Server_ReleaseCarried();
		Pack->Destroy();
		if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
		{
			GM->AddMoney(5, TEXT("Emballages recyclés"));
		}
	}
}
