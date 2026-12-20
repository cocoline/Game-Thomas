#pragma once

#include "CoreMinimal.h"
#include "CarryableActor.h"
#include "PackagingActor.generated.h"

class UStaticMeshComponent;

/** Emballages laissés après l'ouverture d'un carton : à jeter au recyclage ou à ramener dans le camion. */
UCLASS()
class LIVREURMONTEUR_API APackagingActor : public ACarryableActor
{
	GENERATED_BODY()

public:
	APackagingActor();

	virtual FVector GetHalfExtent() const override { return FVector(40.f, 32.f, 9.f); }
	virtual FString GetItemName() const override { return TEXT("les emballages"); }
	virtual float GetSpeedFactor() const override { return 0.95f; }
	virtual bool CanLoadInTruck() const override { return true; }
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Flat1;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Flat2;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Foam;

	virtual void BeginPlay() override;
};
