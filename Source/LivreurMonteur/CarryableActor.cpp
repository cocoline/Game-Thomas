#include "CarryableActor.h"
#include "LivreurCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "LivreurStatics.h"
#include "Engine/World.h"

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
	RefreshCarryVisual();
}

bool ACarryableActor::CanPickUp(const ALivreurCharacter* By) const
{
	return ItemState == EItemState::Libre || ItemState == EItemState::Place || ItemState == EItemState::DansCamion;
}

void ACarryableActor::SetItemState(EItemState NewState)
{
	ItemState = NewState;
	ApplyStateCollision();
	RefreshCarryVisual();
	ForceNetUpdate();
}

void ACarryableActor::OnRep_ItemState()
{
	ApplyStateCollision();
	RefreshCarryVisual();
}

void ACarryableActor::OnRep_Carrier()
{
	RefreshCarryVisual();
}

bool ACarryableActor::IsCarriedByLocalPlayer() const
{
	if (ItemState != EItemState::Porte)
	{
		return false;
	}
	if (Carrier && Carrier->IsLocallyControlled())
	{
		return true;
	}
	// Le porteur peut être répliqué après l'état de l'objet : on regarde aussi le personnage local.
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const ALivreurCharacter* Local = PC ? Cast<ALivreurCharacter>(PC->GetPawn()) : nullptr;
	return Local && Local->IsLocallyControlled() && Local->GetCarried() == this;
}

void ACarryableActor::RefreshCarryVisual()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const bool bWantGhost = IsCarriedByLocalPlayer();
	if (bWantGhost == bGhosted)
	{
		return;
	}
	if (bWantGhost)
	{
		GhostComps.Reset();
		GhostSavedMaterials.Reset();
		TArray<UStaticMeshComponent*> Meshes;
		GetComponents<UStaticMeshComponent>(Meshes);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			if (!Mesh || !Mesh->IsVisible())
			{
				continue;
			}
			UMaterialInterface* Original = Mesh->GetMaterial(0);
			FLinearColor Color(0.8f, 0.8f, 0.8f);
			if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Original))
			{
				Color = MID->K2_GetVectorParameterValue(TEXT("Color"));
			}
			if (LivreurStatics::ApplyGhost(Mesh, Color, 0.42f))
			{
				GhostComps.Add(Mesh);
				GhostSavedMaterials.Add(Original);
			}
		}
		bGhosted = GhostComps.Num() > 0;
	}
	else
	{
		for (int32 i = 0; i < GhostComps.Num(); ++i)
		{
			if (UStaticMeshComponent* Mesh = GhostComps[i])
			{
				Mesh->SetMaterial(0, GhostSavedMaterials[i]);
				Mesh->SetCastShadow(true);
			}
		}
		GhostComps.Reset();
		GhostSavedMaterials.Reset();
		bGhosted = false;
	}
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
