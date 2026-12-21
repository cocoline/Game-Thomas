#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "DeliveryTruck.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class ALivreurCharacter;
class ACarryableActor;
class ULivreurLoopSound;

/**
 * Camion de livraison à conduite arcade.
 * Le conducteur simule le camion localement (réactivité) et envoie sa position au serveur,
 * qui la diffuse aux autres joueurs (interpolée).
 */
UCLASS()
class LIVREURMONTEUR_API ADeliveryTruck : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	ADeliveryTruck();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostNetReceiveLocationAndRotation() override;

	// ---- Places ----
	bool IsLocallyDriven() const;
	ALivreurCharacter* GetDriver() const { return Driver; }
	ALivreurCharacter* GetPassenger() const { return Passenger; }
	FVector GetSeatLocation(int32 Seat) const;
	FVector GetExitLocation(int32 Seat) const;
	void OnSeatLeft(ALivreurCharacter* Character, int32 Seat);
	void EjectEveryone();

	// ---- Conduite (conducteur local) ----
	void SetDriverInput(float InThrottle, float InSteer);
	void SetHandbrake(bool bOn);
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Camion")
	float GetSpeedKmh() const;

	// ---- Réglages de conduite (modifiables dans BP_Camion) ----
	/** Vitesse max en marche avant (cm/s, ~80 km/h). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckMaxForwardSpeed = 2200.f;
	/** Vitesse max en marche arrière (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckMaxReverseSpeed = 700.f;
	/** Accélération (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckAcceleration = 850.f;
	/** Freinage (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckBrakeDecel = 2400.f;
	/** Ralentissement sans gaz (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckCoastDecel = 380.f;
	/** Frein à main (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckHandbrakeDecel = 3200.f;
	/** Vitesse de braquage (degrés/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckMaxYawRate = 52.f;
	/** Vitesse de choc à partir de laquelle les cartons sont abîmés (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Livreur|Conduite")
	float TruckImpactThreshold = 520.f;


	// ---- Chargement ----
	static constexpr int32 NumSlots = 18;
	bool HasFreeSlot() const;
	bool LoadCargo(ACarryableActor* Item);
	void RemoveCargo(ACarryableActor* Item);
	ACarryableActor* GetUnloadCandidate() const;
	int32 CountCargo() const;
	const TArray<TObjectPtr<ACarryableActor>>& GetCargo() const { return Cargo; }

	// ---- Réseau (serveur) ----
	void ServerApplySync(const FVector& Location, float Yaw, float InSpeed);
	void ServerApplyImpact(float ImpactSpeed);
	void ResetTo(const FTransform& Transform);

	// ---- ILivreurInteractable ----
	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	void Simulate(float DeltaSeconds);
	void ReportImpact(float ImpactSpeed);
	bool IsCargoComponent(const UPrimitiveComponent* Comp) const;
	FVector GetSlotLocation(int32 Slot) const;
	UStaticMeshComponent* MakePart(const TCHAR* Name, EShape Shape, const FVector& Center, const FVector& Size, const FRotator& Rot = FRotator::ZeroRotator);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Chassis;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CabLower;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CabRoof;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Dashboard;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> SteeringWheel;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Grille;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HeadlightL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HeadlightR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> DoorL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> DoorR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CargoFloor;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CargoWallL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CargoWallR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CargoFront;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CargoRoof;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Bumper;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Pillars;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> LogoL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> LogoR;
	UPROPERTY(Transient) TObjectPtr<ULivreurLoopSound> EngineSound;

	/** Facteur de vitesse donné par l'amélioration du camion. */
	float GetSpeedUpgradeFactor() const;

	/** Apparence selon le palier d'amélioration du camion (pare-buffle, gyrophares, aileron...). */
	void ApplyLook(int32 Tier);
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> LookParts;
	int32 AppliedLookTier = -1;
	void UpdateEngineSound(float DeltaSeconds);
	float EngineVolume = 0.f;

	UPROPERTY(Replicated) TObjectPtr<ALivreurCharacter> Driver;
	UPROPERTY(Replicated) TObjectPtr<ALivreurCharacter> Passenger;
	UPROPERTY(Replicated) TArray<TObjectPtr<ACarryableActor>> Cargo;

	// Simulation locale
	float Speed = 0.f;
	float Throttle = 0.f;
	float Steer = 0.f;
	bool bHandbrake = false;
	float LastSyncTime = 0.f;
	float LastImpactTime = -10.f;
	float WheelSpin = 0.f;

	// Interpolation (machines qui ne conduisent pas)
	bool bHasNetTarget = false;
	FVector NetTargetLocation = FVector::ZeroVector;
	FRotator NetTargetRotation = FRotator::ZeroRotator;

	// Suivi de la rotation pour faire tourner la vue des occupants avec le camion
	float LastYaw = 0.f;
	FVector LastLocation = FVector::ZeroVector;
	float EstimatedSpeed = 0.f;
};
