#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurTypes.h"
#include "DepotActor.generated.h"

class UStaticMeshComponent;

/** Entrepôt Meubl'Express : géométrie décorative (le tableau et la benne sont des acteurs séparés). */
UCLASS()
class LIVREURMONTEUR_API ADepotActor : public AActor
{
	GENERATED_BODY()

public:
	ADepotActor();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	void Build();

	/** Aménagements selon le palier d'amélioration du dépôt (chariot, quai automatique, toit solaire...). */
	void ApplyLook(int32 Tier);
	UStaticMeshComponent* AddLookShape(USceneComponent* Parent, EShape Shape, const FVector& Center, const FVector& Size, const FLinearColor& Color, bool bCollision = false, const FRotator& Rot = FRotator::ZeroRotator);

	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> LookParts;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> ConveyorBoxes;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> ArmPivot;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Flags;
	int32 AppliedTier = -1;
	float Time = 0.f;
};
