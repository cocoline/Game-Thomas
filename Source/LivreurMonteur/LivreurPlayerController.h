#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "LivreurTypes.h"
#include "LivreurPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class SLivreurPauseMenu;
class SWidget;
class ULivreurLoopSound;

/**
 * Contrôleur du joueur en partie. Crée les actions Enhanced Input par code
 * (aucun asset nécessaire), gère le menu pause et relaie les RPC d'équipe.
 */
UCLASS()
class LIVREURMONTEUR_API ALivreurPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;

	void EnsureInputCreated();
	void AddInputMapping();

	void TogglePauseMenu();
	void OpenPauseMenu();
	void ClosePauseMenu();
	bool IsPauseMenuOpen() const { return PauseMenu.IsValid(); }
	void ToggleHelp();
	bool IsHelpVisible() const { return bShowHelp; }

	/** Dernier appareil utilisé (manette ou clavier/souris), détecté par un préprocesseur Slate. */
	bool IsUsingGamepad() const { return bUsingGamepad; }
	void SetUsingGamepad(bool bGamepad) { bUsingGamepad = bGamepad; }
	/** Remplace les touches clavier/souris d'une invite par les boutons manette si besoin. */
	FString AdaptPrompt(const FString& Text) const;

	/** Commande console « QuoiCa » : affiche le nom de l'objet visé (aide pour signaler un objet bizarre). */
	UFUNCTION(Exec) void QuoiCa();

	UFUNCTION(Server, Reliable) void ServerSetAppearance(const FLivreurAppearance& Appearance);
	UFUNCTION(Server, Reliable) void ServerAbandonContract();
	UFUNCTION(Server, Reliable) void ServerResetTruck();
	UFUNCTION(Client, Reliable) void ClientNotify(const FString& Message, FLinearColor Color);
	/** Le joueur envoie son niveau sauvegardé en arrivant dans la partie. */
	UFUNCTION(Server, Reliable) void ServerSetProgress(int32 Level, int32 XP);
	/** Le serveur informe le joueur de son expérience : sauvegarde locale, message, son. */
	UFUNCTION(Client, Reliable) void ClientProgress(int32 Level, int32 XP, int32 LevelsGained, int32 XPGained);

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Move;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Look;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_LookStick;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Jump;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Sprint;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Interact;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Use;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Rotate;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Tool1;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Tool2;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Tool3;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Tool4;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Tool5;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_ToolNext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_ToolPrev;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Pause;
	UPROPERTY(Transient) TObjectPtr<UInputAction> IA_Help;

private:
	TSharedPtr<SLivreurPauseMenu> PauseMenu;
	TSharedPtr<SWidget> PauseContainer;
	bool bShowHelp = true;
	UPROPERTY(Transient) TObjectPtr<ULivreurLoopSound> Music;
	bool bUsingGamepad = false;
	TSharedPtr<class FLivreurInputDeviceDetector> DeviceDetector;
	FTimerHandle HelpTimer;
};
