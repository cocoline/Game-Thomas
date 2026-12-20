#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LivreurMenuGameMode.generated.h"

/** Mode du menu principal : décor du dépôt, mannequin d'aperçu, aucune pièce jouable. */
UCLASS()
class LIVREURMONTEUR_API ALivreurMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALivreurMenuGameMode();
	virtual void BeginPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override {}
};
