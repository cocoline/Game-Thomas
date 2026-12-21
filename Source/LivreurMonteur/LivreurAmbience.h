#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurMannequin.h"
#include "LivreurAmbience.generated.h"

class UStaticMeshComponent;

/**
 * Vie de la ville : piétons, chiens, circulation et oiseaux.
 * Ces acteurs sont purement décoratifs et simulés localement sur chaque machine (non répliqués) :
 * ils ne bloquent ni le camion ni les joueurs, mais s'arrêtent devant eux.
 */
namespace LivreurAmbience
{
	/** Fait apparaître piétons, voitures et oiseaux d'un quartier (appelé quand le quartier est construit). */
	void SpawnDistrict(UWorld* World, int32 District);

	/** Un habitant assis sur un banc (Transform : banc, regard vers +X). */
	void SpawnSitter(UWorld* World, const FTransform& BenchTransform, int32 Seed);
}

/** Habitant qui se promène sur le trottoir (parfois avec son chien) ou se repose sur un banc. */
UCLASS(NotPlaceable)
class LIVREURMONTEUR_API APedestrianActor : public AActor
{
	GENERATED_BODY()

public:
	APedestrianActor();

	/** A appeler avant FinishSpawning. */
	void InitWalker(int32 InRoad, float InSide, float InAlong, int32 InSeed);
	void InitSitter(int32 InSeed);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	void UpdateWalk(float DeltaSeconds);
	FVector RoadPoint(float InAlong, float Across) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) FMannequinParts Parts;
	UPROPERTY(Transient) TObjectPtr<USceneComponent> DogRoot;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> DogLegs;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DogTail;

	FRandomStream Rand;
	int32 Road = 0;
	float Side = 1.f;
	float Along = 0.f;
	float Dir = 1.f;
	float Speed = 140.f;
	float WalkPhase = 0.f;
	float PauseTimer = 0.f;
	float BarkTimer = 0.f;
	float Time = 0.f;
	bool bSitter = false;
	bool bHasDog = false;
};

/** Voiture, camionnette ou bus qui circule sur une route et fait demi-tour au bout. */
UCLASS(NotPlaceable)
class LIVREURMONTEUR_API ATrafficCar : public AActor
{
	GENERATED_BODY()

public:
	ATrafficCar();

	/** Kind : 0 voiture, 1 camionnette, 2 bus. A appeler avant FinishSpawning. */
	void InitCar(int32 InRoad, float InAlong, float InDir, int32 InKind, int32 InSeed);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	float GetDir() const { return Dir; }
	int32 GetRoad() const { return Road; }
	bool IsTurning() const { return bTurning; }

protected:
	void Build();
	bool IsBlocked(const FVector& Pos, const FVector& Fwd, bool& bOutByPlayer) const;
	FVector LanePoint(float InAlong, float InDir) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> WheelParts;

	FRandomStream Rand;
	int32 Road = 0;
	int32 Kind = 0;
	float Along = 0.f;
	float Dir = 1.f;
	float Speed = 0.f;
	float CruiseSpeed = 1100.f;
	float Length = 420.f;
	float WheelSpin = 0.f;
	float BlockedTime = 0.f;
	float HornCooldown = 0.f;
	bool bTurning = false;
	float TurnAngle = 0.f;
	float TurnEnd = 0.f;
};

/** Petit vol d'oiseaux qui tourne au-dessus d'un quartier et gazouille quand on passe dessous. */
UCLASS(NotPlaceable)
class LIVREURMONTEUR_API ABirdFlock : public AActor
{
	GENERATED_BODY()

public:
	ABirdFlock();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Birds;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Wings;

	TArray<float> Phases;
	TArray<float> Radii;
	TArray<float> Heights;
	float Time = 0.f;
	float ChirpTimer = 4.f;
	float Angular = 0.3f;
};
