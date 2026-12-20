#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "LivreurTypes.h"
#include "LivreurGameState.generated.h"

/** Etat partagé de la partie : argent de l'équipe, réputation, commandes. */
UCLASS()
class LIVREURMONTEUR_API ALivreurGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ALivreurGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated) int32 Money = 0;
	UPROPERTY(Replicated) float Reputation = 3.f;
	UPROPERTY(Replicated) int32 Day = 1;
	UPROPERTY(Replicated) int32 CompletedContracts = 0;
	UPROPERTY(Replicated) TArray<FLivreurContract> Available;
	UPROPERTY(Replicated) FLivreurContract Active;
	UPROPERTY(Replicated) FLivreurSummary LastSummary;

	/** Message affiché chez tous les joueurs. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastNotify(const FString& Message, FLinearColor Color);

	float GetActiveElapsed() const;
};
