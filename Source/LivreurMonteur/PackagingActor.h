#pragma once

#include "CoreMinimal.h"
#include "CarryableActor.h"
#include "PackagingActor.generated.h"

class UStaticMeshComponent;

/**
 * Emballages laissés après l'ouverture d'un carton : un tas de carton et un tas de plastique.
 * A trier dans la bonne benne du dépôt (ou à ranger dans le camion pour les rapporter).
 */
UCLASS()
class LIVREURMONTEUR_API APackagingActor : public ACarryableActor
{
	GENERATED_BODY()

public:
	APackagingActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** A appeler avant FinishSpawning. */
	void InitPackaging(EPackagingKind InKind) { Kind = InKind; }
	EPackagingKind GetKind() const { return Kind; }

	virtual FVector GetHalfExtent() const override { return FVector(40.f, 32.f, 10.f); }
	virtual FString GetItemName() const override { return Kind == EPackagingKind::Plastique ? TEXT("les emballages plastique") : TEXT("les cartons vides"); }
	virtual float GetSpeedFactor() const override { return 0.95f; }
	virtual bool CanLoadInTruck() const override { return true; }
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Flat1;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Flat2;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Foam;

	UPROPERTY(ReplicatedUsing = OnRep_Kind) EPackagingKind Kind = EPackagingKind::Carton;

	UFUNCTION() void OnRep_Kind();
	void ApplyKindLook();

	virtual void BeginPlay() override;
};
