#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "Dumpster.generated.h"

class UStaticMeshComponent;

/** Benne de recyclage du dépôt : on y jette les emballages (+5 €). */
UCLASS()
class LIVREURMONTEUR_API ADumpster : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	ADumpster();
	virtual void BeginPlay() override;

	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Bin;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Lid;
};
