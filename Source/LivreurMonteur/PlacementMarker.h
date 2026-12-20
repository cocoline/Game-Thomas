#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlacementMarker.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/** Emplacement au sol où le client veut son meuble (contour + flèche indiquant l'avant). */
UCLASS()
class LIVREURMONTEUR_API APlacementMarker : public AActor
{
	GENERATED_BODY()

public:
	APlacementMarker();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** A appeler avant FinishSpawning. */
	void InitMarker(int32 InContractId, FName InFurnitureId, bool bInStrict);

	void SetFilled(bool bInFilled);
	bool IsFilled() const { return bFilled; }
	bool IsStrict() const { return bStrict; }
	FName GetFurnitureId() const { return FurnitureId; }
	int32 GetContractId() const { return ContractId; }

protected:
	UFUNCTION()
	void OnRep_Setup();

	void UpdateVisual();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> EdgeFront;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> EdgeBack;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> EdgeLeft;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> EdgeRight;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Arrow;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(ReplicatedUsing = OnRep_Setup) FName FurnitureId;
	UPROPERTY(Replicated) int32 ContractId = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Setup) bool bStrict = false;
	UPROPERTY(ReplicatedUsing = OnRep_Setup) bool bFilled = false;
};
