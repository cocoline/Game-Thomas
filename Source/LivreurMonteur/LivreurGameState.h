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

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 Money = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") float Reputation = 3.f;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 Day = 1;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 CompletedContracts = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") TArray<FLivreurContract> Available;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") FLivreurContract Active;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") FLivreurSummary LastSummary;
	/** Commandes annoncées par des clients fidèles pour les jours suivants. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") TArray<FLivreurPlannedOrder> Planned;

	/** Difficulté choisie par l'hôte. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") ELivreurDifficulty Difficulty = ELivreurDifficulty::Normal;
	/** Niveau le plus élevé parmi les joueurs connectés : débloque meubles, quartiers et améliorations. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 TeamLevel = 1;
	/** Nombre de quartiers construits (la ville s'agrandit avec le niveau). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 UnlockedDistricts = 1;
	/** Palier de chaque amélioration (0 à 3), indexé par EUpgradeKind. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") TArray<int32> Upgrades;

	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Ameliorations")
	int32 GetUpgrade(EUpgradeKind Kind) const;

	/** Message affiché chez tous les joueurs. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastNotify(const FString& Message, FLinearColor Color);

	/** Effet sonore joué chez tous les joueurs. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSound(ELivreurSound Sound, FVector_NetQuantize Location, bool b2D);

	float GetActiveElapsed() const;
};
