#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LivreurTypes.h"
#include "LivreurBlueprints.generated.h"

class UStaticMeshComponent;
class USceneComponent;

/**
 * Ouverture du jeu aux Blueprints.
 *
 * Si un Blueprint du même nom existe dans /Game/Blueprints (créé par Scripts/CreerBlueprints.py),
 * le jeu l'utilise à la place de la classe C++ : BP_Camion remplace ADeliveryTruck, etc.
 * Sinon le jeu fonctionne exactement comme avant.
 */
namespace LivreurBlueprints
{
	/** Dossier des Blueprints du jeu. */
	const TCHAR* Folder();

	/** Classe Blueprint /Game/Blueprints/<Name> si elle existe et dérive de NativeClass, sinon NativeClass. */
	UClass* Resolve(UClass* NativeClass, const TCHAR* Name);

	template<class T>
	TSubclassOf<T> Resolve(const TCHAR* Name)
	{
		return Resolve(T::StaticClass(), Name);
	}

	/** Chemin d'URL du mode de jeu (BP_ModeDeJeu s'il existe). */
	FString GameModeOption();
}

/** Fonctions du jeu utilisables dans n'importe quel Blueprint (catégorie « Meubl'Express »). */
UCLASS()
class LIVREURMONTEUR_API ULivreurBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ---- Formes procédurales (même style que tout le jeu) ----

	/** Ajoute une forme simple colorée (cube, cylindre, sphère, cône) à un acteur. Taille en cm. */
	UFUNCTION(BlueprintCallable, Category = "Meubl'Express|Formes", meta = (DefaultToSelf = "Owner", AdvancedDisplay = "Parent,bCollision,Rotation"))
	static UStaticMeshComponent* AddShape(AActor* Owner, EShape Shape, FVector Center, FVector Size, FLinearColor Color,
		USceneComponent* Parent = nullptr, bool bCollision = true, FRotator Rotation = FRotator::ZeroRotator);

	/** Change la couleur d'une forme (ou de n'importe quel mesh utilisant le matériau de base). */
	UFUNCTION(BlueprintCallable, Category = "Meubl'Express|Formes")
	static void SetShapeColor(UPrimitiveComponent* Component, FLinearColor Color);

	/** Couleur à partir de valeurs 0-255 (comme dans un logiciel de dessin). */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Formes")
	static FLinearColor ColorFromRGB(int32 R, int32 G, int32 B);

	// ---- Sons ----

	/** Joue un son du jeu pour le joueur local. */
	UFUNCTION(BlueprintCallable, Category = "Meubl'Express|Sons", meta = (WorldContext = "WorldContext"))
	static void PlayGameSound(const UObject* WorldContext, ELivreurSound Sound, FVector Location, bool b2D = false);

	/** Joue un son chez tous les joueurs (à appeler sur le serveur). */
	UFUNCTION(BlueprintCallable, Category = "Meubl'Express|Sons", meta = (WorldContext = "WorldContext"))
	static void PlayGameSoundForAll(const UObject* WorldContext, ELivreurSound Sound, FVector Location, bool b2D = false);

	// ---- Partie (serveur) ----

	/** Ajoute (ou retire si négatif) de l'argent à la caisse de l'équipe, avec un message. Serveur uniquement. */
	UFUNCTION(BlueprintCallable, Category = "Meubl'Express|Partie", meta = (WorldContext = "WorldContext"))
	static void AddTeamMoney(const UObject* WorldContext, int32 Amount, const FString& Reason);

	/** Affiche un message chez tous les joueurs. Serveur uniquement. */
	UFUNCTION(BlueprintCallable, Category = "Meubl'Express|Partie", meta = (WorldContext = "WorldContext"))
	static void NotifyAllPlayers(const UObject* WorldContext, const FString& Message, FLinearColor Color = FLinearColor::White);

	/** Argent actuel de l'équipe (tous les joueurs). */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Partie", meta = (WorldContext = "WorldContext"))
	static int32 GetTeamMoney(const UObject* WorldContext);

	/** Niveau de l'équipe (tous les joueurs). */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Partie", meta = (WorldContext = "WorldContext"))
	static int32 GetTeamLevel(const UObject* WorldContext);

	/** Palier actuel d'une amélioration (0 à 3). */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Partie", meta = (WorldContext = "WorldContext"))
	static int32 GetUpgradeTier(const UObject* WorldContext, EUpgradeKind Kind);

	// ---- Données du jeu ----

	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static FString FormatMoney(int32 Amount);

	/** Noms de tous les meubles du catalogue. */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static TArray<FString> GetFurnitureNames();

	/** Nom affiché d'un meuble à partir de son identifiant. */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static FString GetFurnitureName(FName FurnitureId);

	/** Noms de tous les clients (jeux de mots compris). */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static TArray<FString> GetClientNames();

	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static FString GetClientName(int32 ClientIndex);

	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static FString GetUpgradeName(EUpgradeKind Kind);

	/** Prix d'un palier d'amélioration (Tier de 1 à 3). */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static int32 GetUpgradeCost(EUpgradeKind Kind, int32 Tier);

	/** Niveau d'équipe requis pour un palier d'amélioration (Tier de 1 à 3). */
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static int32 GetUpgradeRequiredLevel(EUpgradeKind Kind, int32 Tier);

	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Données")
	static FString GetToolName(ELivreurTool Tool);
};
