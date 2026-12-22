#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "GameFramework/Actor.h"
#include "LivreurTypes.h"
#include "LivreurMannequin.generated.h"

class UStaticMeshComponent;
class USceneComponent;

/**
 * Personnage stylisé construit à partir de formes simples (cubes, sphères, cylindres).
 * Utilisé pour les joueurs, les clients (PNJ) et l'aperçu du menu de personnalisation.
 * L'origine (Root) est aux pieds, le personnage regarde vers +X.
 */
USTRUCT()
struct FMannequinParts
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<USceneComponent> Root = nullptr;
	UPROPERTY() TObjectPtr<USceneComponent> HipL = nullptr;
	UPROPERTY() TObjectPtr<USceneComponent> HipR = nullptr;
	UPROPERTY() TObjectPtr<USceneComponent> ShoulderL = nullptr;
	UPROPERTY() TObjectPtr<USceneComponent> ShoulderR = nullptr;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> LegL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LegR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShoeL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShoeR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Torso = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Belt = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Logo = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ArmL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ArmR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HandL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HandR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EyeL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EyeR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HatMain = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HatExtra = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Accessory = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HairMain = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HairBack = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> HairExtra = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BrowL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BrowR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mouth = nullptr;
	// Détails du design : blanc des yeux, nez, oreilles, cou, col, bretelles de salopette
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EyeWhiteL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EyeWhiteR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Nose = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EarL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EarR = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Neck = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Collar = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> StrapL = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> StrapR = nullptr;

	void ForEachMesh(TFunctionRef<void(UStaticMeshComponent*)> Fn) const;
};

namespace LivreurMannequin
{
	/** A appeler dans un constructeur d'acteur (utilise CreateDefaultSubobject). */
	void Create(AActor* Owner, USceneComponent* Parent, FMannequinParts& Parts, const TCHAR* Prefix);

	/** Applique couleurs, chapeau, accessoire et silhouette (à l'exécution). */
	void Apply(FMannequinParts& Parts, const FLivreurAppearance& Appearance);

	/** Animation procédurale : marche, bras tendus quand on porte, position assise. */
	void Animate(FMannequinParts& Parts, float WalkPhase, float WalkAmount, bool bCarrying, bool bSitting);

	void SetOwnerNoSee(FMannequinParts& Parts, bool bNoSee);

	/** Rend le mannequin "visable" par les traces d'interaction (PNJ clients). */
	void EnableInteractionCollision(FMannequinParts& Parts, FName Tag);
}

/** Mannequin autonome : aperçu dans le menu de personnalisation. */
UCLASS()
class LIVREURMONTEUR_API AMannequinActor : public AActor
{
	GENERATED_BODY()

public:
	AMannequinActor();

	virtual void Tick(float DeltaSeconds) override;

	void SetAppearance(const FLivreurAppearance& Appearance);

	UPROPERTY(EditAnywhere, Category = "Mannequin")
	bool bSpin = true;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Mannequin")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Mannequin")
	FMannequinParts Parts;

	/** Podium de l'aperçu (menu de personnalisation). */
	UPROPERTY(VisibleAnywhere, Category = "Mannequin")
	TObjectPtr<UStaticMeshComponent> Podium;
	UPROPERTY(VisibleAnywhere, Category = "Mannequin")
	TObjectPtr<UStaticMeshComponent> PodiumRim;

	virtual void BeginPlay() override;

	float Time = 0.f;
};
