#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "LivreurTypes.h"
#include "LivreurPlayerState.generated.h"

UCLASS()
class LIVREURMONTEUR_API ALivreurPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Serveur : enregistre l'apparence choisie par le joueur. */
	void SetAppearance(const FLivreurAppearance& InAppearance);
	const FLivreurAppearance& GetAppearance() const { return Appearance; }

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 Deliveries = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 StepsBuilt = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 Mistakes = 0;

	/** Niveau et expérience du personnage (sauvegardés sur la machine du joueur). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 Level = 1;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Livreur") int32 XP = 0;
	bool bProgressReceived = false;

	/** Serveur : ajoute de l'expérience, gère les passages de niveau. Retourne le nombre de niveaux gagnés. */
	int32 AddXP(int32 Amount);
	/** Serveur : niveau envoyé par le joueur à son arrivée. */
	void SetProgress(int32 InLevel, int32 InXP);

protected:
	UFUNCTION()
	void OnRep_Appearance();

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	FLivreurAppearance Appearance;
};
