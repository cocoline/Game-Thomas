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

	UPROPERTY(Replicated) int32 Deliveries = 0;
	UPROPERTY(Replicated) int32 StepsBuilt = 0;
	UPROPERTY(Replicated) int32 Mistakes = 0;

protected:
	UFUNCTION()
	void OnRep_Appearance();

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	FLivreurAppearance Appearance;
};
