#pragma once

#include "CoreMinimal.h"
#include "LivreurTypes.h"

class AActor;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UTextRenderComponent;

/**
 * Fonctions utilitaires pour construire des objets à partir des formes de base du moteur
 * (/Engine/BasicShapes). Tout le jeu fonctionne ainsi sans aucun asset binaire ;
 * les meshes peuvent ensuite être remplacés par des assets Fab (voir README).
 */
namespace LivreurStatics
{
	UStaticMesh* GetShapeMesh(EShape Shape);

	/**
	 * Style low poly : version à facettes (ombrage plat) des formes rondes, générée une seule fois à l'exécution.
	 * Mêmes dimensions que les formes du moteur (100 cm, centrées). Le cube est déjà low poly.
	 */
	UStaticMesh* GetLowPolyMesh(EShape Shape);
	/** Remplace la forme ronde d'un composant par sa version low poly (appelé automatiquement par SetColor). */
	void ApplyLowPoly(UStaticMeshComponent* Comp);
	/** Palette du style low poly : couleurs un peu plus vives et lumineuses. */
	FLinearColor Stylize(const FLinearColor& Color);
	UMaterialInterface* GetBaseMaterial();

	/** Applique une couleur : matériau partagé par couleur (paramètre "Color" de BasicShapeMaterial). */
	void SetColor(UPrimitiveComponent* Comp, const FLinearColor& Color);

	/** Matériau partagé d'une couleur (créé une seule fois pour tout le jeu). */
	UMaterialInterface* GetColorMaterial(const FLinearColor& Color);
	bool IsSharedColorMaterial(const UMaterialInterface* Material);

	/**
	 * Optimisation : regroupe les formes de décor immobiles d'un acteur (même forme, même couleur)
	 * en maillages instanciés — un seul appel de dessin par groupe au lieu d'un par pièce.
	 * Ne touche qu'aux formes ajoutées par AddShape directement sous la racine, visibles et sans tag.
	 * Retourne le nombre de pièces fusionnées.
	 */
	int32 MergeStaticShapes(AActor* Owner, const TSet<const USceneComponent*>& Keep = TSet<const USceneComponent*>());

	/** Règle mesh, position (centre) et échelle (taille en cm) d'un composant. Utilisable dans un constructeur. */
	void ConfigureShape(UStaticMeshComponent* Comp, EShape Shape, const FVector& Center, const FVector& SizeCm, const FRotator& Rotation = FRotator::ZeroRotator);

	/** Crée et enregistre un composant forme à l'exécution (BeginPlay). */
	UStaticMeshComponent* AddShape(AActor* Owner, USceneComponent* Parent, EShape Shape, const FVector& Center, const FVector& SizeCm,
		const FLinearColor& Color, bool bCollision = true, const FRotator& Rotation = FRotator::ZeroRotator);

	/** Crée et enregistre un texte 3D à l'exécution. Le texte est lisible depuis le côté +X du composant. */
	UTextRenderComponent* AddText(AActor* Owner, USceneComponent* Parent, const FString& Text, const FVector& Location,
		const FRotator& Rotation, float WorldSize, const FColor& Color);

	/** Réglages communs d'un texte 3D (constructeur ou exécution). */
	void SetupText(UTextRenderComponent* Text, float WorldSize, const FColor& Color);

	/**
	 * Police des textes 3D : remplace les caractères absents de la police par défaut des TextRender
	 * (€, tirets longs, guillemets typographiques, œ…) par des équivalents qui s'affichent.
	 */
	FString Sanitize3D(const FString& In);
	void SetText3D(UTextRenderComponent* Text, const FString& Str);

	/** Coupe un texte en lignes d'au plus MaxChars caractères (sur les espaces). */
	FString WrapText(const FString& In, int32 MaxChars);

	void DisableCollision(UPrimitiveComponent* Comp);

	/**
	 * Matériau translucide du moteur utilisé pour rendre un objet semi-transparent
	 * (objet porté). Peut être nul si le moteur ne le fournit pas.
	 */
	UMaterialInterface* GetGhostMaterial();

	/** Remplace le matériau d'un composant par une version translucide de la couleur donnée. Retourne false si impossible. */
	bool ApplyGhost(UPrimitiveComponent* Comp, const FLinearColor& Color, float Opacity);

	/**
	 * Densité du décor vivant selon la qualité graphique choisie (Basse 0,4 · Moyenne 0,7 · Haute 0,9 · Épique 1).
	 * Sert à réduire le nombre de passants, touffes d'herbe et fleurs sur les petites configurations.
	 */
	float DetailFactor();

	FString FormatTime(float Seconds);
	FString FormatMoney(int32 Amount);
}
