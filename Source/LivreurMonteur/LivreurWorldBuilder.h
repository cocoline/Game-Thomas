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
class UPostProcessComponent;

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
	/** Cache les objets décoratifs hérités de la carte moteur (le cube sur la route devant le dépôt). */
	void HideMapLeftovers();
	/** Routes, trottoirs, marquages, lampadaires et panneaux d'un quartier. */
	void BuildDistrict(int32 District);
	void BuildVegetation();
	/** Prairie : nuances d'herbe, touffes et fleurs sauvages (instanciées, peu coûteuses). */
	void BuildMeadow();
	/** Clôtures blanches autour des jardins des maisons d'un quartier. */
	void BuildFences(int32 District);
	/** Bancs, poubelles et jardinières le long des trottoirs d'une route. */
	void BuildStreetFurniture(int32 RoadIndex, FRandomStream& Rand);
	/** Petit parc avec fontaine (centre-ville). */
	void BuildPark();
	void AddBench(const FTransform& T, FRandomStream& Rand, float SitterChance);
	UInstancedStaticMeshComponent* MakeInstanced(EShape Shape, const FLinearColor& Color, bool bCollision);
	bool IsFreeSpot(const FVector2D& P, float Margin) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UExponentialHeightFogComponent> Fog;
	/** Étalonnage de l'image : couleurs, contraste, halo lumineux, vignettage. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPostProcessComponent> PostProcess;
	/** Nuages low poly qui dérivent dans le ciel. */
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Clouds;

	int32 BuiltDistricts = 0;
	bool bHasPark = false;
	FVector2D ParkCenter = FVector2D::ZeroVector;
};
