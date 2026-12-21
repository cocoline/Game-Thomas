#pragma once

#include "CoreMinimal.h"
#include "LivreurTypes.generated.h"

/** Outils disponibles dans la ceinture du monteur (touches 1 à 5). */
UENUM(BlueprintType)
enum class ELivreurTool : uint8
{
	Mains     UMETA(DisplayName = "Mains"),
	Cutter    UMETA(DisplayName = "Cutter"),
	Tournevis UMETA(DisplayName = "Tournevis"),
	CleAllen  UMETA(DisplayName = "Cle Allen"),
	Marteau   UMETA(DisplayName = "Marteau"),
	Count     UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ECartonSize : uint8
{
	Petit,
	Moyen,
	Grand
};

UENUM(BlueprintType)
enum class EClientKind : uint8
{
	Particulier,
	Entreprise
};

/** Etat d'un objet transportable (carton, meuble, emballages). */
UENUM(BlueprintType)
enum class EItemState : uint8
{
	Libre,       // posé au sol
	Porte,       // dans les bras d'un joueur
	DansCamion,  // rangé dans la remorque
	Place        // meuble installé chez le client
};

/** Matière d'un tas d'emballages, pour le tri au dépôt. */
UENUM(BlueprintType)
enum class EPackagingKind : uint8
{
	Carton,
	Plastique
};

UENUM(BlueprintType)
enum class EShape : uint8
{
	Cube,
	Cylindre,
	Sphere,
	Cone
};

/** Difficulté choisie par l'hôte au lancement de la partie. */
UENUM(BlueprintType)
enum class ELivreurDifficulty : uint8
{
	Facile,
	Normal,
	Difficile
};

/** Améliorations de l'entreprise (débloquées par le niveau, achetées au dépôt). */
UENUM(BlueprintType)
enum class EUpgradeKind : uint8
{
	Outils,
	Camion,
	Depot,
	Count UMETA(Hidden)
};

/** Effets sonores (générés par code, voir LivreurAudio). */
UENUM(BlueprintType)
enum class ELivreurSound : uint8
{
	Click,
	PickUp,
	Drop,
	Load,
	Cutter,
	Screw,
	Allen,
	Hammer,
	Hands,
	StepWrong,
	FurnitureDone,
	Placed,
	OrderAccepted,
	DeliveryDone,
	LevelUp,
	Upgrade,
	Crash,
	Recycle,
	Door,
	Horn,
	Bird,
	Bark,
	Count UMETA(Hidden)
};

/** Exigences possibles d'un client (masque de bits). */
namespace LivreurDemand
{
	enum Type : int32
	{
		Ponctuel        = 1 << 0, // délai strict
		Soigneux        = 1 << 1, // cartons intacts
		Perfectionniste = 1 << 2, // aucune erreur de montage
		Maniaque        = 1 << 3, // placement précis (pas d'aimantation)
		Propre          = 1 << 4  // aucun emballage laissé sur place
	};
}

/** Apparence personnalisable d'un personnage (joueur ou client). */
USTRUCT(BlueprintType)
struct FLivreurAppearance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Name = TEXT("Livreur");

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor SkinColor = FLinearColor(0.74f, 0.44f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor ShirtColor = FLinearColor(0.85f, 0.25f, 0.02f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor PantsColor = FLinearColor(0.03f, 0.05f, 0.12f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor HatColor = FLinearColor(0.9f, 0.6f, 0.02f);

	/** 0 aucun, 1 casquette, 2 casque de chantier, 3 bonnet, 4 haut-de-forme, 5 bob */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 HatType = 1;

	/** 0 aucun, 1 lunettes, 2 moustache, 3 barbe, 4 nez de clown */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 FaceAccessory = 0;

	/** 0 mince, 1 normal, 2 costaud */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 BodyType = 1;

	/** 0 homme, 1 femme */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 Gender = 0;

	/** 0 rasé, 1 court, 2 mi-long, 3 long, 4 queue de cheval, 5 chignon, 6 bouclé, 7 crête */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 HairStyle = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor HairColor = FLinearColor(0.16f, 0.08f, 0.04f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor EyeColor = FLinearColor(0.03f, 0.03f, 0.035f);
};

/** Une commande de livraison/montage. */
USTRUCT(BlueprintType)
struct FLivreurContract
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 Id = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 ClientIndex = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 HouseIndex = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") TArray<FName> Items;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 Demands = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") float TimeLimit = 300.f;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") float StartServerTime = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 Reward = 0;
	/** N-ième commande de ce client (2 et plus = client fidèle). */
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 OrderNumber = 1;

	bool IsValid() const { return Id > 0; }
	bool Has(int32 Demand) const { return (Demands & Demand) != 0; }
};

/** Commande qu'un client satisfait a promis de passer un jour prochain. */
USTRUCT(BlueprintType)
struct FLivreurPlannedOrder
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 ClientIndex = 0;
	/** Jour à partir duquel la commande arrive sur le tableau. */
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 Day = 1;
};

/** Bilan affiché à tous les joueurs quand un client signe le bon de livraison. */
USTRUCT(BlueprintType)
struct FLivreurSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 Serial = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") FString ClientName;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") float Stars = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 Pay = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") int32 Tip = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") float Elapsed = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") TArray<FString> Lines;
	UPROPERTY(BlueprintReadOnly, Category = "Livreur") FString Quote;
};
