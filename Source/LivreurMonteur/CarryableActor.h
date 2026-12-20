#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "LivreurTypes.h"
#include "CarryableActor.generated.h"

class ALivreurCharacter;
class ADeliveryTruck;

/**
 * Base de tout objet que l'on peut porter : cartons, meubles montés, emballages.
 * L'origine (Base) est au centre de la face inférieure de l'objet.
 */
UCLASS(Abstract)
class LIVREURMONTEUR_API ACarryableActor : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	ACarryableActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Demi-dimensions (X/Y emprise, Z demi-hauteur) pour porter et poser l'objet. */
	virtual FVector GetHalfExtent() const { return FVector(30.f); }
	virtual FString GetItemName() const { return TEXT("l'objet"); }
	virtual float GetSpeedFactor() const { return 1.f; }
	virtual bool CanPickUp(const ALivreurCharacter* By) const;
	virtual bool CanLoadInTruck() const { return false; }

	/** Appelés sur le serveur. */
	virtual void OnPickedUp(ALivreurCharacter* By) {}
	virtual void OnDropped(ALivreurCharacter* By) {}

	void SetItemState(EItemState NewState);
	EItemState GetItemState() const { return ItemState; }

	// ILivreurInteractable
	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;

	UPROPERTY(Replicated)
	TObjectPtr<ALivreurCharacter> Carrier;

	UPROPERTY(Replicated)
	TObjectPtr<ADeliveryTruck> InTruck;

	/** Rotation supplémentaire choisie par le joueur avec R avant de poser. */
	UPROPERTY(Replicated)
	float PlaceYaw = 0.f;

	UPROPERTY(Replicated)
	int32 ContractId = 0;

protected:
	UFUNCTION()
	void OnRep_ItemState();

	/** Recalcule la collision de tous les composants selon l'état. */
	void ApplyStateCollision();

	UPROPERTY(VisibleAnywhere, Category = "Objet")
	TObjectPtr<USceneComponent> Base;

	UPROPERTY(ReplicatedUsing = OnRep_ItemState)
	EItemState ItemState = EItemState::Libre;
};
