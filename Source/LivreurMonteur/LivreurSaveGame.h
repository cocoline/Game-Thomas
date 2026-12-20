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
};
