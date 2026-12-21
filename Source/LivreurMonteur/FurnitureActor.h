#pragma once

#include "CoreMinimal.h"
#include "CarryableActor.h"
#include "FurnitureActor.generated.h"

class UStaticMeshComponent;
class APlacementMarker;
struct FFurnitureDef;

/**
 * Meuble : apparaît en kit (pile de planches) après l'ouverture des cartons.
 * Chaque étape de montage demande le BON outil (clic gauche maintenu).
 * Une fois monté, il se porte jusqu'à son emplacement chez le client.
 */
UCLASS()
class LIVREURMONTEUR_API AFurnitureActor : public ACarryableActor
{
	GENERATED_BODY()

public:
	AFurnitureActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** A appeler avant FinishSpawning. */
	void InitFurniture(int32 InContractId, FName InFurnitureId, int32 InItemIndex, int32 InCartonsNeeded);

	/** Un carton de plus a été ouvert pour ce meuble. */
	void AddCarton(float CartonDamage);

	const FFurnitureDef* GetDef() const;
	FName GetFurnitureId() const { return FurnitureId; }
	int32 GetItemIndex() const { return ItemIndex; }
	int32 GetStepsDone() const { return StepsDone; }
	int32 GetNumSteps() const;
	int32 GetMistakes() const { return Mistakes; }
	int32 GetCartonsUnpacked() const { return CartonsUnpacked; }
	int32 GetCartonsNeeded() const { return CartonsNeeded; }
	bool IsAssembled() const;
	bool IsReadyToAssemble() const;
	float GetAverageCartonDamage() const;
	bool IsDelivered() const { return bDelivered; }

	void SetDelivered();

	UPROPERTY(Replicated)
	float PlacementError = 0.f;

	/** Emplacement occupé (serveur uniquement). */
	TWeakObjectPtr<APlacementMarker> Marker;

	virtual FVector GetHalfExtent() const override;
	virtual FString GetItemName() const override;
	virtual float GetSpeedFactor() const override;
	virtual bool CanPickUp(const ALivreurCharacter* By) const override;
	virtual void OnPickedUp(ALivreurCharacter* By) override;
	virtual void OnDropped(ALivreurCharacter* By) override;

	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual bool GetUseInfo(const ALivreurCharacter* By, ELivreurTool Tool, FText& OutText, float& OutDuration) const override;
	virtual bool UsesMiniGame() const override { return true; }
	virtual void Use(ALivreurCharacter* By, ELivreurTool Tool) override;

protected:
	UFUNCTION()
	void OnRep_FurnitureId();

	UFUNCTION()
	void OnRep_Progress();

	void BuildParts();
	void UpdatePartVisuals();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(ReplicatedUsing = OnRep_FurnitureId) FName FurnitureId;
	UPROPERTY(Replicated) int32 ItemIndex = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Progress) int32 StepsDone = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Progress) int32 CartonsUnpacked = 0;
	UPROPERTY(Replicated) int32 CartonsNeeded = 1;
	UPROPERTY(Replicated) int32 Mistakes = 0;
	UPROPERTY(Replicated) float CartonDamageTotal = 0.f;
	UPROPERTY(Replicated) bool bDelivered = false;
};
