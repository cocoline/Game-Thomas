#include "CarryableActor.h"
#include "LivreurCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Components/PrimitiveComponent.h"

ACarryableActor::ACarryableActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(30.f);

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
}

void ACarryableActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACarryableActor, ItemState);
	DOREPLIFETIME(ACarryableActor, Carrier);
	DOREPLIFETIME(ACarryableActor, InTruck);
	DOREPLIFETIME(ACarryableActor, PlaceYaw);
	DOREPLIFETIME(ACarryableActor, ContractId);
}

void ACarryableActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyStateCollision();
}

bool ACarryableActor::CanPickUp(const ALivreurCharacter* By) const
{
	return ItemState == EItemState::Libre || ItemState == EItemState::Place || ItemState == EItemState::DansCamion;
}

void ACarryableActor::SetItemState(EItemState NewState)
{
	ItemState = NewState;
	ApplyStateCollision();
	ForceNetUpdate();
}

void ACarryableActor::OnRep_ItemState()
{
	ApplyStateCollision();
}

void ACarryableActor::ApplyStateCollision()
{
	TArray<UPrimitiveComponent*> Prims;
	GetComponents<UPrimitiveComponent>(Prims);
	for (UPrimitiveComponent* Prim : Prims)
	{
		if (Prim->ComponentHasTag(TEXT("NoCol")))
		{
			Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			continue;
		}
		switch (ItemState)
		{
		case EItemState::Porte:
			Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			break;
		case EItemState::Place:
			Prim->SetCollisionObjectType(ECC_WorldDynamic);
			Prim->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Prim->SetCollisionResponseToAllChannels(ECR_Ignore);
			Prim->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Prim->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			break;
		default:
			// Libre ou dans le camion : visable mais on peut marcher au travers (pas de blocage).
			Prim->SetCollisionObjectType(ECC_WorldDynamic);
			Prim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Prim->SetCollisionResponseToAllChannels(ECR_Ignore);
			Prim->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			break;
		}
	}
}

FText ACarryableActor::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	if (!By || By->GetCarried() || !CanPickUp(By))
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("E : Prendre %s"), *GetItemName()));
}

void ACarryableActor::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	if (By)
	{
		By->Server_PickUp(this);
	}
}
