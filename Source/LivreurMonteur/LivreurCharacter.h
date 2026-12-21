#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LivreurTypes.h"
#include "LivreurMannequin.h"
#include "LivreurCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class ACarryableActor;
class ADeliveryTruck;
struct FInputActionValue;

/** Place occupée dans le camion (répliquée d'un bloc). */
USTRUCT()
struct FLivreurSeatInfo
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<ADeliveryTruck> Truck = nullptr;
	UPROPERTY() int32 Seat = -1; // 0 conducteur, 1 passager
};

/** Mini-jeux de montage : chaque outil a son propre exercice d'adresse. */
enum class ELivreurMiniGame : uint8
{
	None,
	Equilibre,   // Mains : garder la pièce alignée (maintenir / relâcher le clic)
	Vissage,     // Tournevis : tourner la souris ou le stick droit en cercles
	Sequence,    // Clé Allen et cutter : enchaîner les directions affichées
	Frappe       // Marteau : frapper quand l'aiguille est dans la zone verte
};

/** Etat local du mini-jeu en cours (joueur local uniquement, lu par le HUD). */
struct FLivreurMiniGameState
{
	ELivreurMiniGame Kind = ELivreurMiniGame::None;
	TWeakObjectPtr<AActor> Target;
	FString StepText;
	float Time = 0.f;
	float Progress = 0.f;
	/** Equilibre : position de la pièce ; Frappe : position de l'aiguille (0..1). */
	float Cursor = 0.f;
	float CursorVel = 0.f;
	float ZoneCenter = 0.5f;
	float ZoneHalf = 0.1f;
	float Speed = 1.f;
	int32 Hits = 0;
	int32 HitsNeeded = 3;
	/** Séquence : 0 haut, 1 droite, 2 bas, 3 gauche. */
	TArray<uint8> Sequence;
	int32 SeqIndex = 0;
	/** Vissage : rotation cumulée (radians) et nécessaire. */
	float Accum = 0.f;
	float Needed = 1.f;
	float LastAngle = 0.f;
	bool bHasAngle = false;
	bool bHold = false;
	bool bMoveLatched = false;
	/** Instants (Time) de la dernière erreur / réussite, pour les flashs du HUD. */
	float ErrorAt = -10.f;
	float GoodAt = -10.f;
	float SoundTimer = 0.f;
};

/** Livreur-monteur jouable en vue à la première personne. */
UCLASS()
class LIVREURMONTEUR_API ALivreurCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ALivreurCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;

	void RefreshAppearance();

	// ---- Etat ----
	ACarryableActor* GetCarried() const { return Carried; }
	ADeliveryTruck* GetSeatedTruck() const { return Seat.Truck; }
	int32 GetSeatIndex() const { return Seat.Seat; }
	bool IsDriving() const;
	ELivreurTool GetTool() const { return CurrentTool; }
	FString GetDisplayName() const;

	// ---- HUD (joueur local) ----
	const FText& GetInteractPrompt() const { return InteractPrompt; }
	const FText& GetUsePrompt() const { return UsePrompt; }
	const FText& GetInfoPrompt() const { return InfoPrompt; }
	float GetHoldProgress() const;
	const FLivreurMiniGameState& GetMiniGame() const { return Mini; }
	bool IsInMiniGame() const { return Mini.Kind != ELivreurMiniGame::None; }

	// ---- Actions serveur (appelées par les acteurs du jeu) ----
	void Server_PickUp(ACarryableActor* Item);
	/** Détache l'objet porté sans le poser (pour le donner au camion, à la benne...). */
	ACarryableActor* Server_ReleaseCarried();
	void Server_DropCarried();
	void Server_SitInTruck(ADeliveryTruck* Truck, int32 SeatIndex);
	void Server_LeaveTruck();
	void NotifyOwner(const FString& Message, const FLinearColor& Color = FLinearColor::White);

	// ---- RPC ----
	UFUNCTION(Server, Reliable) void ServerInteract(AActor* Target, UPrimitiveComponent* Comp);
	UFUNCTION(Server, Reliable) void ServerUse(AActor* Target, ELivreurTool Tool);
	UFUNCTION(Server, Reliable) void ServerSetTool(ELivreurTool Tool);
	UFUNCTION(Server, Reliable) void ServerRotateCarried(float DeltaYaw);
	UFUNCTION(Server, Reliable) void ServerSetSprint(bool bNewSprint);
	UFUNCTION(Server, Unreliable) void ServerSyncTruck(ADeliveryTruck* Truck, FVector_NetQuantize10 Location, float Yaw, float Speed);
	UFUNCTION(Server, Reliable) void ServerTruckImpact(ADeliveryTruck* Truck, float ImpactSpeed);
	UFUNCTION(Client, Reliable) void ClientSnapTo(FVector Location, FRotator Rotation);

protected:
	// ---- Entrées ----
	void Input_Move(const FInputActionValue& Value);
	void Input_MoveStop(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_LookStick(const FInputActionValue& Value);
	void Input_JumpStart();
	void Input_JumpStop();
	void Input_SprintStart();
	void Input_SprintStop();
	void Input_Interact();
	void Input_UseStart();
	void Input_UseStop();
	void Input_Rotate();
	void Input_Tool1();
	void Input_Tool2();
	void Input_Tool3();
	void Input_Tool4();
	void Input_Tool5();
	void Input_ToolNext();
	void Input_ToolPrev();

	void SelectTool(ELivreurTool Tool);
	void UpdateFocus();
	void UpdateUseHold(float DeltaSeconds);

	// ---- Mini-jeux de montage (LivreurCharacterMiniGame.cpp) ----
	void StartMiniGame(AActor* Target, const FString& StepText);
	void UpdateMiniGame(float DeltaSeconds);
	void EndMiniGame(bool bSuccess);
	void MiniGameClick();
	void MiniGameMove(const FVector2D& V);
	void MiniGameRotate(const FVector2D& V);
	FLivreurMiniGameState Mini;
	/** Durée d'action réduite par l'amélioration des outils. */
	float GetToolTimeFactor() const;
	void UpdateFirstPersonVisuals(float DeltaSeconds);
	void UpdateToolMeshes();
	void ApplySeatState();
	void ApplyPendingSnap();

	UFUNCTION() void OnRep_Carried();
	UFUNCTION() void OnRep_Seat();
	UFUNCTION() void OnRep_Tool();

	// ---- Composants ----
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<USceneComponent> HoldPoint;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<USceneComponent> FPRig;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPArmL;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPArmR;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPHandL;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPHandR;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPToolA;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPToolB;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPToolC;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> FPToolD;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> TPTool;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UStaticMeshComponent> TPToolB;

	/** Palier d'amélioration des outils déjà appliqué aux formes des outils (-1 : pas encore). */
	int32 AppliedToolTier = -1;
	/** Pièces de l'outil en vue FPS réellement utilisées par la forme courante (bits 0 à 3). */
	uint8 FPToolMask = 0x3;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") TObjectPtr<UTextRenderComponent> NameTag;
	UPROPERTY(VisibleAnywhere, Category = "Livreur") FMannequinParts Body;

	// ---- Etat répliqué ----
	UPROPERTY(ReplicatedUsing = OnRep_Carried) TObjectPtr<ACarryableActor> Carried;
	UPROPERTY(ReplicatedUsing = OnRep_Seat) FLivreurSeatInfo Seat;
	UPROPERTY(ReplicatedUsing = OnRep_Tool) ELivreurTool CurrentTool = ELivreurTool::Mains;
	UPROPERTY(Replicated) bool bSprinting = false;

	// ---- Etat local ----
	TWeakObjectPtr<ADeliveryTruck> AppliedTruck;
	TWeakObjectPtr<ACarryableActor> LastCarriedVisual;
	TWeakObjectPtr<AActor> FocusActor;
	TWeakObjectPtr<UPrimitiveComponent> FocusComp;
	TWeakObjectPtr<AActor> UseTarget;
	FText InteractPrompt;
	FText UsePrompt;
	FText InfoPrompt;
	bool bUseHeld = false;
	float UseElapsed = 0.f;
	float UseDuration = 0.f;
	float ToolSoundTimer = 0.f;
	float WalkPhase = 0.f;
	float ToolAnimTime = 0.f;
	bool bHasPendingSnap = false;
	FVector PendingSnapLocation = FVector::ZeroVector;
	FRotator PendingSnapRotation = FRotator::ZeroRotator;

	static constexpr float WalkSpeed = 430.f;
	static constexpr float SprintSpeed = 700.f;
	static constexpr float InteractRange = 360.f;
	static constexpr float StickYawRate = 170.f;   // degrés/s au stick droit
	static constexpr float StickPitchRate = 110.f;
};
