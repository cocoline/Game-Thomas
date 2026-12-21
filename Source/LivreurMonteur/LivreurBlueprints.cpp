#include "LivreurBlueprints.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "LivreurAudio.h"
#include "LivreurGameMode.h"
#include "LivreurGameState.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

const TCHAR* LivreurBlueprints::Folder()
{
	return TEXT("/Game/Blueprints");
}

UClass* LivreurBlueprints::Resolve(UClass* NativeClass, const TCHAR* Name)
{
	if (!NativeClass || !Name)
	{
		return NativeClass;
	}
	const FString PackagePath = FString::Printf(TEXT("%s/%s"), Folder(), Name);
	if (!FPackageName::DoesPackageExist(PackagePath))
	{
		return NativeClass;
	}
	const FString ClassPath = FString::Printf(TEXT("%s.%s_C"), *PackagePath, Name);
	UClass* Loaded = LoadClass<UObject>(nullptr, *ClassPath);
	if (Loaded && Loaded->IsChildOf(NativeClass))
	{
		return Loaded;
	}
	UE_LOG(LogTemp, Warning, TEXT("Meubl'Express : %s existe mais ne dérive pas de %s, classe C++ utilisée."), *PackagePath, *NativeClass->GetName());
	return NativeClass;
}

FString LivreurBlueprints::GameModeOption()
{
	UClass* Mode = Resolve(ALivreurGameMode::StaticClass(), TEXT("BP_ModeDeJeu"));
	return FString(TEXT("game=")) + Mode->GetPathName();
}

// ---------------------------------------------------------------------------

UStaticMeshComponent* ULivreurBlueprintLibrary::AddShape(AActor* Owner, EShape Shape, FVector Center, FVector Size, FLinearColor Color,
	USceneComponent* Parent, bool bCollision, FRotator Rotation)
{
	return LivreurStatics::AddShape(Owner, Parent, Shape, Center, Size, Color, bCollision, Rotation);
}

void ULivreurBlueprintLibrary::SetShapeColor(UPrimitiveComponent* Component, FLinearColor Color)
{
	LivreurStatics::SetColor(Component, Color);
}

FLinearColor ULivreurBlueprintLibrary::ColorFromRGB(int32 R, int32 G, int32 B)
{
	return LivreurData::SRGB((uint8)FMath::Clamp(R, 0, 255), (uint8)FMath::Clamp(G, 0, 255), (uint8)FMath::Clamp(B, 0, 255));
}

void ULivreurBlueprintLibrary::PlayGameSound(const UObject* WorldContext, ELivreurSound Sound, FVector Location, bool b2D)
{
	LivreurAudio::Play(WorldContext, Sound, Location, b2D);
}

void ULivreurBlueprintLibrary::PlayGameSoundForAll(const UObject* WorldContext, ELivreurSound Sound, FVector Location, bool b2D)
{
	LivreurAudio::PlayAll(WorldContext, Sound, Location, b2D);
}

namespace
{
	ALivreurGameMode* BpGameMode(const UObject* WorldContext)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
		return World ? World->GetAuthGameMode<ALivreurGameMode>() : nullptr;
	}

	const ALivreurGameState* BpGameState(const UObject* WorldContext)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
		return World ? World->GetGameState<ALivreurGameState>() : nullptr;
	}
}

void ULivreurBlueprintLibrary::AddTeamMoney(const UObject* WorldContext, int32 Amount, const FString& Reason)
{
	if (ALivreurGameMode* GM = BpGameMode(WorldContext))
	{
		GM->AddMoney(Amount, Reason);
	}
}

void ULivreurBlueprintLibrary::NotifyAllPlayers(const UObject* WorldContext, const FString& Message, FLinearColor Color)
{
	if (ALivreurGameMode* GM = BpGameMode(WorldContext))
	{
		GM->NotifyAll(Message, Color);
	}
}

int32 ULivreurBlueprintLibrary::GetTeamMoney(const UObject* WorldContext)
{
	const ALivreurGameState* GS = BpGameState(WorldContext);
	return GS ? GS->Money : 0;
}

int32 ULivreurBlueprintLibrary::GetTeamLevel(const UObject* WorldContext)
{
	const ALivreurGameState* GS = BpGameState(WorldContext);
	return GS ? GS->TeamLevel : 1;
}

int32 ULivreurBlueprintLibrary::GetUpgradeTier(const UObject* WorldContext, EUpgradeKind Kind)
{
	const ALivreurGameState* GS = BpGameState(WorldContext);
	return GS ? GS->GetUpgrade(Kind) : 0;
}

FString ULivreurBlueprintLibrary::FormatMoney(int32 Amount)
{
	return LivreurStatics::FormatMoney(Amount);
}

TArray<FString> ULivreurBlueprintLibrary::GetFurnitureNames()
{
	TArray<FString> Names;
	for (const FFurnitureDef& Def : LivreurData::GetFurniture())
	{
		Names.Add(Def.Name);
	}
	return Names;
}

FString ULivreurBlueprintLibrary::GetFurnitureName(FName FurnitureId)
{
	const FFurnitureDef* Def = LivreurData::FindFurniture(FurnitureId);
	return Def ? Def->Name : FString();
}

TArray<FString> ULivreurBlueprintLibrary::GetClientNames()
{
	TArray<FString> Names;
	for (const FClientDef& Def : LivreurData::GetClients())
	{
		Names.Add(Def.Name);
	}
	return Names;
}

FString ULivreurBlueprintLibrary::GetClientName(int32 ClientIndex)
{
	const FClientDef* Def = LivreurData::GetClient(ClientIndex);
	return Def ? Def->Name : FString();
}

FString ULivreurBlueprintLibrary::GetUpgradeName(EUpgradeKind Kind)
{
	return LivreurProgress::UpgradeName(Kind);
}

int32 ULivreurBlueprintLibrary::GetUpgradeCost(EUpgradeKind Kind, int32 Tier)
{
	return LivreurProgress::TierCost(Kind, FMath::Clamp(Tier, 1, LivreurProgress::NumTiers()));
}

int32 ULivreurBlueprintLibrary::GetUpgradeRequiredLevel(EUpgradeKind Kind, int32 Tier)
{
	return LivreurProgress::TierRequiredLevel(Kind, FMath::Clamp(Tier, 1, LivreurProgress::NumTiers()));
}

FString ULivreurBlueprintLibrary::GetToolName(ELivreurTool Tool)
{
	return LivreurData::GetToolName(Tool);
}
