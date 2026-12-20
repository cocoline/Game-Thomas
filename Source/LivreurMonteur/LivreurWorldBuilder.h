#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurTypes.h"
#include "LivreurWorldBuilder.generated.h"

class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;

/**
 * Génère la ville à l'exécution : sol, routes, trottoirs, arbres, lampadaires,
 * panneaux de rues, soleil, ciel et brouillard. Identique sur toutes les machines.
 */
UCLASS()
class LIVREURMONTEUR_API ALivreurWorldBuilder : public AActor
{
	GENERATED_BODY()

public:
	ALivreurWorldBuilder();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	void BuildGround();
	/** Routes, trottoirs, marquages, lampadaires et panneaux d'un quartier. */
	void BuildDistrict(int32 District);
	void BuildVegetation();
	UInstancedStaticMeshComponent* MakeInstanced(EShape Shape, const FLinearColor& Color, bool bCollision);
	bool IsFreeSpot(const FVector2D& P, float Margin) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UExponentialHeightFogComponent> Fog;

	int32 BuiltDistricts = 0;
};
