#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "LivreurTypes.h"
#include "LivreurSaveGame.generated.h"

/** Profil du joueur (apparence) et carrière de l'hôte (argent, réputation). */
UCLASS()
class LIVREURMONTEUR_API ULivreurSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() FLivreurAppearance Appearance;
	UPROPERTY() bool bHasAppearance = false;
	UPROPERTY() int32 Money = 0;
	UPROPERTY() float Reputation = 3.f;
	UPROPERTY() int32 CompletedContracts = 0;
	UPROPERTY() FString LastServerName;
	UPROPERTY() FString LastJoinAddress;

	// Progression du personnage (propre à chaque joueur)
	UPROPERTY() int32 PlayerLevel = 1;
	UPROPERTY() int32 PlayerXP = 0;

	// Entreprise de l'hôte : paliers d'amélioration (outils, camion, dépôt)
	UPROPERTY() TArray<int32> Upgrades;

	// Historique des clients : adresse attitrée, nombre de commandes, commandes promises
	UPROPERTY() TMap<int32, int32> ClientHomes;
	UPROPERTY() TMap<int32, int32> ClientOrders;
	UPROPERTY() TArray<FLivreurPlannedOrder> PlannedOrders;

	// Réglages
	UPROPERTY() uint8 Difficulty = 1;
	UPROPERTY() float MusicVolume = 0.6f;
	UPROPERTY() float SfxVolume = 1.f;
};
