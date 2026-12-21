#pragma once

#include "CoreMinimal.h"
#include "LivreurTypes.h"

/** Une pièce de meuble = une étape de montage. */
struct FFurniturePartDef
{
	FString Name;
	EShape Shape = EShape::Cube;
	FVector Center = FVector::ZeroVector; // position du centre, Z mesuré depuis le sol
	FVector Size = FVector(10.f);         // dimensions en cm
	FLinearColor Color = FLinearColor::White;
	ELivreurTool Tool = ELivreurTool::Mains;
};

struct FFurnitureDef
{
	FName Id;
	FString Name;
	ECartonSize CartonSize = ECartonSize::Moyen;
	int32 NumCartons = 1;
	int32 Price = 50;
	float SpeedFactor = 0.8f; // ralentissement quand on le porte monté
	bool bHome = true;
	bool bOffice = false;
	int32 RequiredLevel = 1; // niveau d'équipe nécessaire pour le voir dans les commandes
	TArray<FFurniturePartDef> Parts;

	// Calculés automatiquement
	FVector HalfExtent = FVector(50.f); // X/Y demi-emprise, Z demi-hauteur
};

struct FClientDef
{
	FString Name;
	EClientKind Kind = EClientKind::Particulier;
	int32 Demands = 0;
	FString Pitch;       // présentation sur le tableau des commandes
	FString HappyQuote;  // client satisfait
	FString AngryQuote;  // client mécontent
	FString Complaint;   // réflexion pendant le travail
};

struct FHouseDef
{
	FVector Location = FVector::ZeroVector;
	float Yaw = 0.f;               // la façade (porte) regarde vers +X local
	EClientKind Kind = EClientKind::Particulier;
	float Depth = 1000.f;          // dimension selon X local
	float Width = 1200.f;          // dimension selon Y local
	FLinearColor WallColor = FLinearColor::White;
	FLinearColor RoofColor = FLinearColor::Red;
	FString Address;
	int32 District = 0;            // quartier (débloqué avec le niveau)
};

/** Tronçon de route rectiligne (axe X ou Y). Sert au décor et au GPS. */
struct FLivreurRoad
{
	FVector2D A = FVector2D::ZeroVector;
	FVector2D B = FVector2D::ZeroVector;
	int32 District = 0;
	FString Name;
};

namespace LivreurData
{
	FLinearColor SRGB(uint8 R, uint8 G, uint8 B);

	const TArray<FFurnitureDef>& GetFurniture();
	const FFurnitureDef* FindFurniture(FName Id);

	const TArray<FClientDef>& GetClients();
	const FClientDef* GetClient(int32 Index);

	const TArray<FHouseDef>& GetHouses();

	FLivreurAppearance MakeClientAppearance(int32 ClientIndex);
	FLivreurAppearance MakeRandomAppearance(FRandomStream& Stream);

	FString GetToolName(ELivreurTool Tool);
	FString GetStepText(const FFurniturePartDef& Part, int32 StepIndex);

	const TArray<int32>& AllDemandFlags();
	FString GetDemandName(int32 Flag);
	FString GetDemandDescription(int32 Flag);
	FString DescribeDemands(int32 Demands);
	int32 CountDemands(int32 Demands);

	FVector GetCartonSize(ECartonSize Size);

	const TArray<FLinearColor>& SkinPalette();
	const TArray<FLinearColor>& ClothPalette();
	int32 NumHatTypes();
	FString HatName(int32 Type);
	int32 NumAccessories();
	FString AccessoryName(int32 Type);
	int32 NumBodyTypes();
	FString BodyName(int32 Type);
	int32 NumGenders();
	FString GenderName(int32 Gender);
	int32 NumHairStyles();
	FString HairName(int32 Style);
	const TArray<FLinearColor>& HairPalette();
	const TArray<FLinearColor>& EyePalette();
}

/** Progression : niveaux, déblocages, améliorations, difficulté. */
namespace LivreurProgress
{
	int32 MaxLevel();
	/** XP nécessaire pour passer du niveau Level au suivant. */
	int32 XPToNext(int32 Level);

	int32 NumDistricts();
	int32 DistrictUnlockLevel(int32 District);
	int32 DistrictsForLevel(int32 Level);
	FString DistrictName(int32 District);

	int32 MaxItemsForLevel(int32 Level);
	int32 MaxDemandsForLevel(int32 Level, ELivreurDifficulty Difficulty);

	// Améliorations (3 paliers chacune)
	int32 NumTiers();
	FString UpgradeName(EUpgradeKind Kind);
	FString TierDescription(EUpgradeKind Kind, int32 Tier); // Tier de 1 à NumTiers
	int32 TierRequiredLevel(EUpgradeKind Kind, int32 Tier);
	int32 TierCost(EUpgradeKind Kind, int32 Tier);
	float ToolTimeFactor(int32 ToolTier);
	float TruckSpeedFactor(int32 TruckTier);
	float TruckDamageFactor(int32 TruckTier);
	float DepotPayBonus(int32 DepotTier);
	bool DepotAutoLoad(int32 DepotTier);
	int32 RecycleValue(int32 DepotTier);

	// Difficulté
	FString DifficultyName(ELivreurDifficulty D);
	FString DifficultyDescription(ELivreurDifficulty D);
	float DifficultyTimeFactor(ELivreurDifficulty D);  // 0 = pas de limite de temps
	float DifficultyRewardFactor(ELivreurDifficulty D);
	float DifficultyXPFactor(ELivreurDifficulty D);
	float DifficultyDamageFactor(ELivreurDifficulty D);
	float DifficultyPenaltyFactor(ELivreurDifficulty D);
}

/** Positions fixes de la ville (le monde est généré par code). */
namespace LivreurLayout
{
	FVector DepotCenter();
	FVector DepotDeliveryPoint();
	FTransform TruckParking();
	FTransform BoardTransform();
	/** Les deux bennes de tri, devant le dépôt côté est. */
	FTransform DumpsterTransform(EPackagingKind Kind);
	FVector CartonSpawnLocation(int32 Index);
	FTransform PlayerSpawn(int32 Index);
	bool IsNearDepot(const FVector& Location);
	FTransform MenuPreviewTransform();
	FTransform MenuCameraTransform();
	FTransform MenuTruckTransform();

	/** Toutes les routes de la ville (tous quartiers). */
	const TArray<FLivreurRoad>& GetRoads();
	float RoadWidth();
	/** Etabli des améliorations, contre le mur est du dépôt. */
	FTransform WorkbenchTransform();
}
