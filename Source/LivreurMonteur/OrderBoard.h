#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "OrderBoard.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/** Tableau des commandes du dépôt : 3 commandes au choix + bouton d'abandon. */
UCLASS()
class LIVREURMONTEUR_API AOrderBoard : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	AOrderBoard();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

	static constexpr int32 NumPanels = 3;

protected:
	int32 GetPanelIndex(const UPrimitiveComponent* Comp) const;
	void RefreshTexts();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Frame;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> AbandonButton;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Title;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> AbandonText;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> PlannedText;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Panels;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UTextRenderComponent>> PanelTexts;

	float RefreshTimer = 0.f;
};
