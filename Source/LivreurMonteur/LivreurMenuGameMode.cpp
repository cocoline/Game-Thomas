#include "LivreurMenuGameMode.h"
#include "LivreurMenuPlayerController.h"
#include "LivreurWorldBuilder.h"
#include "LivreurMannequin.h"
#include "LivreurGameInstance.h"
#include "LivreurData.h"
#include "DepotActor.h"
#include "DeliveryTruck.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "Engine/World.h"

ALivreurMenuGameMode::ALivreurMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ALivreurMenuPlayerController::StaticClass();
	HUDClass = AHUD::StaticClass();
}

void ALivreurMenuGameMode::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<ALivreurWorldBuilder>(ALivreurWorldBuilder::StaticClass(), FTransform::Identity, Params);
	World->SpawnActor<ADepotActor>(ADepotActor::StaticClass(), FTransform(LivreurLayout::DepotCenter()), Params);
	World->SpawnActor<ADeliveryTruck>(ADeliveryTruck::StaticClass(), LivreurLayout::MenuTruckTransform(), Params);

	AMannequinActor* Preview = World->SpawnActor<AMannequinActor>(AMannequinActor::StaticClass(), LivreurLayout::MenuPreviewTransform(), Params);
	if (Preview)
	{
		Preview->Tags.Add(TEXT("Apercu"));
		if (const ULivreurGameInstance* GI = GetGameInstance<ULivreurGameInstance>())
		{
			Preview->SetAppearance(GI->GetAppearance());
		}
	}

	ACameraActor* Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), LivreurLayout::MenuCameraTransform(), Params);
	if (Cam)
	{
		Cam->Tags.Add(TEXT("MenuCamera"));
		Cam->GetCameraComponent()->SetFieldOfView(55.f);
		Cam->GetCameraComponent()->bConstrainAspectRatio = false;
	}

	if (ULivreurGameInstance* GI = GetGameInstance<ULivreurGameInstance>())
	{
		GI->DestroySessionIfAny();
	}
}
