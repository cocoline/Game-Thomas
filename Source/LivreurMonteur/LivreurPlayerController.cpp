#include "LivreurPlayerController.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "LivreurPlayerState.h"
#include "LivreurGameInstance.h"
#include "LivreurGameMode.h"
#include "LivreurHUD.h"
#include "LivreurAudio.h"
#include "LivreurData.h"
#include "SLivreurPauseMenu.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWeakWidget.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"

void ALivreurPlayerController::EnsureInputCreated()
{
	if (Mapping)
	{
		return;
	}
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Livreur"));

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, Name);
		A->ValueType = Type;
		return A;
	};
	IA_Move = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	IA_Look = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	IA_LookStick = MakeAction(TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
	IA_Jump = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	IA_Sprint = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	IA_Interact = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
	IA_Use = MakeAction(TEXT("IA_Use"), EInputActionValueType::Boolean);
	IA_Rotate = MakeAction(TEXT("IA_Rotate"), EInputActionValueType::Boolean);
	IA_Tool1 = MakeAction(TEXT("IA_Tool1"), EInputActionValueType::Boolean);
	IA_Tool2 = MakeAction(TEXT("IA_Tool2"), EInputActionValueType::Boolean);
	IA_Tool3 = MakeAction(TEXT("IA_Tool3"), EInputActionValueType::Boolean);
	IA_Tool4 = MakeAction(TEXT("IA_Tool4"), EInputActionValueType::Boolean);
	IA_Tool5 = MakeAction(TEXT("IA_Tool5"), EInputActionValueType::Boolean);
	IA_ToolNext = MakeAction(TEXT("IA_ToolNext"), EInputActionValueType::Boolean);
	IA_ToolPrev = MakeAction(TEXT("IA_ToolPrev"), EInputActionValueType::Boolean);
	IA_Pause = MakeAction(TEXT("IA_Pause"), EInputActionValueType::Boolean);
	IA_Help = MakeAction(TEXT("IA_Help"), EInputActionValueType::Boolean);

	// Déplacements : ZQSD (AZERTY), WASD (QWERTY) et flèches
	auto MapMove = [this](const FKey& Key, bool bForwardAxis, bool bNegate)
	{
		FEnhancedActionKeyMapping& M = Mapping->MapKey(IA_Move, Key);
		if (bForwardAxis)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Mapping);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			M.Modifiers.Add(Swizzle);
		}
		if (bNegate)
		{
			M.Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
		}
	};
	MapMove(EKeys::Z, true, false);
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::Up, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::Down, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::Right, false, false);
	MapMove(EKeys::Q, false, true);
	MapMove(EKeys::A, false, true);
	MapMove(EKeys::Left, false, true);

	{
		FEnhancedActionKeyMapping& M = Mapping->MapKey(IA_Look, EKeys::Mouse2D);
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Mapping);
		Negate->bX = false;
		Negate->bY = true;
		Negate->bZ = false;
		M.Modifiers.Add(Negate);
	}

	Mapping->MapKey(IA_Jump, EKeys::SpaceBar);
	Mapping->MapKey(IA_Sprint, EKeys::LeftShift);
	Mapping->MapKey(IA_Interact, EKeys::E);
	Mapping->MapKey(IA_Use, EKeys::LeftMouseButton);
	Mapping->MapKey(IA_Rotate, EKeys::R);
	Mapping->MapKey(IA_Rotate, EKeys::RightMouseButton);

	// Outils : rangée de chiffres (QWERTY et AZERTY) + pavé numérique + molette
	Mapping->MapKey(IA_Tool1, EKeys::One);
	Mapping->MapKey(IA_Tool1, EKeys::Ampersand);
	Mapping->MapKey(IA_Tool1, EKeys::NumPadOne);
	Mapping->MapKey(IA_Tool2, EKeys::Two);
	Mapping->MapKey(IA_Tool2, EKeys::E_AccentAigu);
	Mapping->MapKey(IA_Tool2, EKeys::NumPadTwo);
	Mapping->MapKey(IA_Tool3, EKeys::Three);
	Mapping->MapKey(IA_Tool3, EKeys::Quote);
	Mapping->MapKey(IA_Tool3, EKeys::NumPadThree);
	Mapping->MapKey(IA_Tool4, EKeys::Four);
	Mapping->MapKey(IA_Tool4, EKeys::Apostrophe);
	Mapping->MapKey(IA_Tool4, EKeys::NumPadFour);
	Mapping->MapKey(IA_Tool5, EKeys::Five);
	Mapping->MapKey(IA_Tool5, EKeys::LeftParantheses);
	Mapping->MapKey(IA_Tool5, EKeys::NumPadFive);
	Mapping->MapKey(IA_ToolNext, EKeys::MouseScrollDown);
	Mapping->MapKey(IA_ToolPrev, EKeys::MouseScrollUp);

	// ---- Manette (Xbox / PlayStation via XInput, Steam Input...) ----
	{
		// Stick gauche : se déplacer / conduire (Y = accélérer, X = tourner)
		FEnhancedActionKeyMapping& M = Mapping->MapKey(IA_Move, EKeys::Gamepad_Left2D);
		UInputModifierDeadZone* Dead = NewObject<UInputModifierDeadZone>(Mapping);
		Dead->LowerThreshold = 0.2f;
		M.Modifiers.Add(Dead);
	}
	{
		// Stick droit : regarder (vitesse appliquée par le personnage, en degrés/seconde)
		FEnhancedActionKeyMapping& M = Mapping->MapKey(IA_LookStick, EKeys::Gamepad_Right2D);
		UInputModifierDeadZone* Dead = NewObject<UInputModifierDeadZone>(Mapping);
		Dead->LowerThreshold = 0.15f;
		M.Modifiers.Add(Dead);
	}
	Mapping->MapKey(IA_Jump, EKeys::Gamepad_FaceButton_Bottom);        // A / Croix : sauter, frein à main
	Mapping->MapKey(IA_Interact, EKeys::Gamepad_FaceButton_Left);      // X / Carré : interagir
	Mapping->MapKey(IA_Use, EKeys::Gamepad_RightTrigger);              // RT / R2 : utiliser l'outil
	Mapping->MapKey(IA_Rotate, EKeys::Gamepad_FaceButton_Right);       // B / Rond : pivoter l'objet
	Mapping->MapKey(IA_Rotate, EKeys::Gamepad_LeftTrigger);            // LT / L2 : pivoter l'objet
	Mapping->MapKey(IA_Sprint, EKeys::Gamepad_LeftThumbstick);         // L3 : courir
	Mapping->MapKey(IA_ToolNext, EKeys::Gamepad_RightShoulder);        // RB / R1 : outil suivant
	Mapping->MapKey(IA_ToolPrev, EKeys::Gamepad_LeftShoulder);         // LB / L1 : outil précédent
	Mapping->MapKey(IA_ToolNext, EKeys::Gamepad_DPad_Right);
	Mapping->MapKey(IA_ToolPrev, EKeys::Gamepad_DPad_Left);
	Mapping->MapKey(IA_Tool1, EKeys::Gamepad_DPad_Up);                 // Croix haut : mains
	Mapping->MapKey(IA_Tool2, EKeys::Gamepad_DPad_Down);               // Croix bas : cutter
	Mapping->MapKey(IA_Pause, EKeys::Gamepad_Special_Right);           // Menu / Options : pause
	Mapping->MapKey(IA_Help, EKeys::Gamepad_Special_Left);             // Vue / Share : aide

	Mapping->MapKey(IA_Pause, EKeys::Escape);
	Mapping->MapKey(IA_Pause, EKeys::P);
	Mapping->MapKey(IA_Help, EKeys::F1);
	Mapping->MapKey(IA_Help, EKeys::H);
}

void ALivreurPlayerController::AddInputMapping()
{
	EnsureInputCreated();
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Sub->RemoveMappingContext(Mapping);
			Sub->AddMappingContext(Mapping, 0);
		}
	}
}

void ALivreurPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	EnsureInputCreated();
	AddInputMapping();
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(IA_Pause, ETriggerEvent::Started, this, &ALivreurPlayerController::TogglePauseMenu);
		EIC->BindAction(IA_Help, ETriggerEvent::Started, this, &ALivreurPlayerController::ToggleHelp);
	}
}

/**
 * Observe toutes les entrées avant le jeu (fonctionne aussi dans les menus) pour savoir
 * si le joueur utilise la manette ou le clavier/souris. Ne consomme aucune entrée.
 */
class FLivreurInputDeviceDetector : public IInputProcessor
{
public:
	explicit FLivreurInputDeviceDetector(ALivreurPlayerController* InOwner) : Owner(InOwner) {}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		Set(InKeyEvent.GetKey().IsGamepadKey());
		return false;
	}

	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override
	{
		// Les sticks envoient de petites valeurs en permanence : on ne bascule qu'au-delà d'un seuil.
		if (InAnalogInputEvent.GetKey().IsGamepadKey() && FMath::Abs(InAnalogInputEvent.GetAnalogValue()) > 0.3f)
		{
			Set(true);
		}
		return false;
	}

	virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.GetCursorDelta().SizeSquared() > 4.f)
		{
			Set(false);
		}
		return false;
	}

	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		Set(false);
		return false;
	}

	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override
	{
		Set(false);
		return false;
	}

private:
	void Set(bool bGamepad)
	{
		if (ALivreurPlayerController* PC = Owner.Get())
		{
			PC->SetUsingGamepad(bGamepad);
		}
	}

	TWeakObjectPtr<ALivreurPlayerController> Owner;
};

void ALivreurPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	AddInputMapping();
	if (FSlateApplication::IsInitialized())
	{
		DeviceDetector = MakeShared<FLivreurInputDeviceDetector>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(DeviceDetector);
	}
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);

	if (ULivreurGameInstance* GI = GetGameInstance<ULivreurGameInstance>())
	{
		ServerSetAppearance(GI->GetAppearance());
		ServerSetProgress(GI->GetPlayerLevel(), GI->GetPlayerXP());
	}
	// Musique d'ambiance (générée par code)
	Music = NewObject<ULivreurLoopSound>(this);
	Music->RegisterComponent();
	Music->Start(&LivreurAudio::GetMusic(0), true, true, 0.5f);
	// L'aide des commandes s'affiche au début puis se replie (F1 / H pour la rouvrir).
	GetWorldTimerManager().SetTimer(HelpTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { bShowHelp = false; }), 25.f, false);
}

void ALivreurPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClosePauseMenu();
	if (DeviceDetector.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(DeviceDetector);
	}
	DeviceDetector.Reset();
	Super::EndPlay(EndPlayReason);
}

void ALivreurPlayerController::ToggleHelp()
{
	bShowHelp = !bShowHelp;
	GetWorldTimerManager().ClearTimer(HelpTimer);
}

void ALivreurPlayerController::TogglePauseMenu()
{
	if (IsPauseMenuOpen())
	{
		ClosePauseMenu();
	}
	else
	{
		OpenPauseMenu();
	}
}

void ALivreurPlayerController::OpenPauseMenu()
{
	ULocalPlayer* LP = GetLocalPlayer();
	if (PauseMenu.IsValid() || !LP || !LP->ViewportClient)
	{
		return;
	}
	PauseMenu = SNew(SLivreurPauseMenu).OwnerPC(this);
	PauseContainer = SNew(SWeakWidget).PossiblyNullContent(PauseMenu);
	LP->ViewportClient->AddViewportWidgetContent(PauseContainer.ToSharedRef(), 50);

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(PauseMenu);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	SetShowMouseCursor(true);
	if (GetNetMode() == NM_Standalone)
	{
		SetPause(true);
	}
}

void ALivreurPlayerController::ClosePauseMenu()
{
	if (!PauseMenu.IsValid())
	{
		return;
	}
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (LP->ViewportClient && PauseContainer.IsValid())
		{
			LP->ViewportClient->RemoveViewportWidgetContent(PauseContainer.ToSharedRef());
		}
	}
	PauseMenu.Reset();
	PauseContainer.Reset();
	if (IsLocalController())
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
		if (GetNetMode() == NM_Standalone)
		{
			SetPause(false);
		}
	}
}

void ALivreurPlayerController::ServerSetAppearance_Implementation(const FLivreurAppearance& Appearance)
{
	if (ALivreurPlayerState* PS = GetPlayerState<ALivreurPlayerState>())
	{
		PS->SetAppearance(Appearance);
	}
}

void ALivreurPlayerController::ServerAbandonContract_Implementation()
{
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		const APlayerState* PS = GetPlayerState<APlayerState>();
		GM->AbandonContract(PS ? PS->GetPlayerName() : FString());
	}
}

void ALivreurPlayerController::ServerResetTruck_Implementation()
{
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->ResetTruck();
	}
}

void ALivreurPlayerController::ServerSetProgress_Implementation(int32 Level, int32 XP)
{
	ALivreurPlayerState* PS = GetPlayerState<ALivreurPlayerState>();
	if (!PS || PS->bProgressReceived)
	{
		return;
	}
	PS->SetProgress(Level, XP);
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->RecomputeTeamLevel(false);
	}
}

void ALivreurPlayerController::ClientProgress_Implementation(int32 Level, int32 XP, int32 LevelsGained, int32 XPGained)
{
	if (ULivreurGameInstance* GI = GetGameInstance<ULivreurGameInstance>())
	{
		GI->SetPlayerProgress(Level, XP);
	}
	if (LevelsGained > 0)
	{
		LivreurAudio::Play(this, ELivreurSound::LevelUp, FVector::ZeroVector, true);
		ClientNotify_Implementation(FString::Printf(TEXT("NIVEAU %d ! Votre livreur progresse."), Level), FLinearColor(1.f, 0.85f, 0.2f));
	}
	else if (XPGained > 0)
	{
		ClientNotify_Implementation(FString::Printf(TEXT("+%d XP (%d / %d)"), XPGained, XP, LivreurProgress::XPToNext(Level)), FLinearColor(0.6f, 0.85f, 1.f));
	}
}

void ALivreurPlayerController::ClientNotify_Implementation(const FString& Message, FLinearColor Color)
{
	if (ALivreurHUD* LHUD = Cast<ALivreurHUD>(GetHUD()))
	{
		LHUD->AddNotification(Message, Color);
	}
}

FString ALivreurPlayerController::AdaptPrompt(const FString& Text) const
{
	if (!bUsingGamepad)
	{
		return Text;
	}
	FString Out = Text;
	Out.ReplaceInline(TEXT("Z/S : avancer/reculer    Q/D : tourner    Espace : frein à main"),
		TEXT("Stick G : avancer/reculer/tourner    A : frein à main"));
	Out.ReplaceInline(TEXT("Clic gauche (maintenir)"), TEXT("RT (maintenir)"));
	Out.ReplaceInline(TEXT("Clic gauche"), TEXT("RT"));
	Out.ReplaceInline(TEXT("(1-5) et maintenez le clic gauche"), TEXT("(LB / RB) et maintenez RT"));
	Out.ReplaceInline(TEXT("(1-5) et cliquez"), TEXT("(LB / RB) et appuyez sur RT"));
	Out.ReplaceInline(TEXT("R : Pivoter"), TEXT("B : Pivoter"));
	if (Out.StartsWith(TEXT("E : ")))
	{
		Out = TEXT("X : ") + Out.RightChop(4);
	}
	Out.ReplaceInline(TEXT("    E : "), TEXT("    X : "));
	return Out;
}

void ALivreurPlayerController::QuoiCa()
{
	FVector ViewLoc;
	FRotator ViewRot;
	GetPlayerViewPoint(ViewLoc, ViewRot);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LivreurQuoiCa), true, GetPawn());
	FHitResult Hit;
	FString Msg = TEXT("QuoiCa : rien sous le viseur (ou objet sans collision).");
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, ViewLoc + ViewRot.Vector() * 8000.f, ECC_Visibility, Params))
	{
		const AActor* HitActor = Hit.GetActor();
		const UPrimitiveComponent* Comp = Hit.GetComponent();
		const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Comp);
		Msg = FString::Printf(TEXT("QuoiCa : acteur %s (classe %s) | composant %s | mesh %s | position %s"),
			HitActor ? *HitActor->GetName() : TEXT("aucun"),
			HitActor ? *HitActor->GetClass()->GetName() : TEXT("-"),
			Comp ? *Comp->GetName() : TEXT("-"),
			(SMC && SMC->GetStaticMesh()) ? *SMC->GetStaticMesh()->GetName() : TEXT("-"),
			*Hit.ImpactPoint.ToCompactString());
	}
	UE_LOG(LogTemp, Warning, TEXT("%s"), *Msg);
	ClientMessage(Msg);
	if (ALivreurHUD* LHUD = Cast<ALivreurHUD>(GetHUD()))
	{
		LHUD->AddNotification(Msg, FLinearColor::Yellow);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 20.f, FColor::Yellow, Msg);
	}
}
