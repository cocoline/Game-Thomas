#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "LivreurTypes.h"
#include "UpgradeStation.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Borne du dépôt pour améliorer les outils, le camion ou le dépôt.
 * Chaque palier demande un niveau d'équipe minimum et se paie avec la caisse.
 */
UCLASS()
class LIVREURMONTEUR_API AUpgradeStation : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	AUpgradeStation();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** A appeler avant FinishSpawning. */
	void InitStation(EUpgradeKind InKind) { Kind = InKind; }

	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	UFUNCTION() void OnRep_Kind();
	void Build();
	void RefreshText();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Console;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Screen;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> ScreenText;

	UPROPERTY(ReplicatedUsing = OnRep_Kind) EUpgradeKind Kind = EUpgradeKind::Outils;

	bool bBuilt = false;
	float RefreshTimer = 0.f;
};
