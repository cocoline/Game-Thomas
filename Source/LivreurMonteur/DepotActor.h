#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DepotActor.generated.h"

/** Entrepôt Meubl'Express : géométrie décorative (le tableau et la benne sont des acteurs séparés). */
UCLASS()
class LIVREURMONTEUR_API ADepotActor : public AActor
{
	GENERATED_BODY()

public:
	ADepotActor();
	virtual void BeginPlay() override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	void Build();
};
