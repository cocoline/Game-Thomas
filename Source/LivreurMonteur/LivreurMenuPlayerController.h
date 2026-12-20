#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "LivreurMenuPlayerController.generated.h"

class SLivreurMainMenu;
class SWidget;
class AMannequinActor;
class ULivreurLoopSound;

UCLASS()
class LIVREURMONTEUR_API ALivreurMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	AMannequinActor* GetPreview() const;

private:
	void TryShowMenu();

	TSharedPtr<SLivreurMainMenu> Menu;
	TSharedPtr<SWidget> Container;
	bool bViewSet = false;
	UPROPERTY(Transient) TObjectPtr<ULivreurLoopSound> Music;
};
