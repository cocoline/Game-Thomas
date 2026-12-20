#include "LivreurMenuPlayerController.h"
#include "LivreurMannequin.h"
#include "SLivreurMainMenu.h"
#include "LivreurAudio.h"
#include "Camera/CameraActor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWeakWidget.h"
#include "EngineUtils.h"

void ALivreurMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		TryShowMenu();
		Music = NewObject<ULivreurLoopSound>(this);
		Music->RegisterComponent();
		Music->Start(&LivreurAudio::GetMusic(1), true, true, 0.55f);
	}
}

void ALivreurMenuPlayerController::TryShowMenu()
{
	ULocalPlayer* LP = GetLocalPlayer();
	if (Menu.IsValid() || !LP || !LP->ViewportClient)
	{
		return;
	}
	Menu = SNew(SLivreurMainMenu).OwnerPC(this);
	Container = SNew(SWeakWidget).PossiblyNullContent(Menu);
	LP->ViewportClient->AddViewportWidgetContent(Container.ToSharedRef(), 10);

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Menu);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	SetShowMouseCursor(true);
}

void ALivreurMenuPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsLocalController())
	{
		return;
	}
	if (!bViewSet)
	{
		for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("MenuCamera")))
			{
				SetViewTarget(*It);
				bViewSet = true;
				break;
			}
		}
	}
	if (!Menu.IsValid())
	{
		TryShowMenu();
	}
}

void ALivreurMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (LP->ViewportClient && Container.IsValid())
		{
			LP->ViewportClient->RemoveViewportWidgetContent(Container.ToSharedRef());
		}
	}
	Menu.Reset();
	Container.Reset();
	Super::EndPlay(EndPlayReason);
}

AMannequinActor* ALivreurMenuPlayerController::GetPreview() const
{
	for (TActorIterator<AMannequinActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Apercu")))
		{
			return *It;
		}
	}
	return nullptr;
}
