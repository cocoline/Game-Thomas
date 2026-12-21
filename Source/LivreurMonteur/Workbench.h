#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "LivreurTypes.h"
#include "Workbench.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Etabli du dépôt : remplace les trois bornes d'amélioration.
 * Trois postes côte à côte : OUTILS (panneau à outils), CAMION (maquette) et DÉPÔT (plans).
 * On vise un poste pour voir le prochain palier et l'acheter avec la caisse.
 */
UCLASS()
class LIVREURMONTEUR_API AWorkbench : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	AWorkbench();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	/** Poste visé (d'après la zone d'interaction touchée), -1 si aucun. */
	int32 PostFromComp(const UPrimitiveComponent* Comp) const;
	void BuildDecor();
	void RefreshPosts();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Top;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Shelf;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Pegboard;

	/** Zones invisibles devant chaque poste : ce sont elles que vise le joueur (créées dans le constructeur pour le réseau). */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ZoneOutils;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ZoneCamion;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ZoneDepot;

	UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> ScreenTexts;
	/** Voyants de palier : 3 par poste, allumés selon le niveau d'amélioration. */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> TierLeds;
	/** Maquette du camion (sa couleur suit la livrée du vrai camion). */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> ModelCab;
	/** Panneaux solaires de la maquette du dépôt (palier 3). */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ModelSolar;

	/** Palier affiché par poste (Outils, Camion, Dépôt), pour ne rafraîchir que ce qui change. */
	int32 Shown[3] = { -1, -1, -1 };
	int32 ShownLevel = -1;
	float RefreshTimer = 0.f;
};
