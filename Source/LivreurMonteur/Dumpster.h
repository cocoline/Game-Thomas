#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "LivreurTypes.h"
#include "Dumpster.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Grosse benne de tri du dépôt : une pour le CARTON (bleue), une pour le PLASTIQUE (jaune).
 * Bon tri : la prime de recyclage. Erreur de tri : une amende du même montant.
 */
UCLASS()
class LIVREURMONTEUR_API ADumpster : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	ADumpster();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** A appeler avant FinishSpawning. */
	void InitBin(EPackagingKind InKind) { Accepts = InKind; }

	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	UFUNCTION() void OnRep_Accepts();
	UFUNCTION() void OnRep_Filled();
	void ApplyLook();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SlopeFront;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SlopeBack;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Rim;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Content;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SignBoard;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> SignText;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> SideText;

	UPROPERTY(ReplicatedUsing = OnRep_Accepts) EPackagingKind Accepts = EPackagingKind::Carton;
	/** Nombre de tas jetés (remplit visuellement la benne, se vide toute seule). */
	UPROPERTY(ReplicatedUsing = OnRep_Filled) int32 Filled = 0;

	float EmptyTimer = 0.f;
};
