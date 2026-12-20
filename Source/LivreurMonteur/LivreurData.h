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
}

/** Positions fixes de la ville (le monde est généré par code). */
namespace LivreurLayout
{
	FVector DepotCenter();
	FVector DepotDeliveryPoint();
	FTransform TruckParking();
	FTransform BoardTransform();
	FTransform DumpsterTransform();
	FVector CartonSpawnLocation(int32 Index);
	FTransform PlayerSpawn(int32 Index);
	bool IsNearDepot(const FVector& Location);
	FTransform MenuPreviewTransform();
	FTransform MenuCameraTransform();
	FTransform MenuTruckTransform();
}
