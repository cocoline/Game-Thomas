#include "LivreurGameState.h"
#include "LivreurHUD.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

ALivreurGameState::ALivreurGameState()
{
	SetNetUpdateFrequency(10.f);
}

void ALivreurGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALivreurGameState, Money);
	DOREPLIFETIME(ALivreurGameState, Reputation);
	DOREPLIFETIME(ALivreurGameState, Day);
	DOREPLIFETIME(ALivreurGameState, CompletedContracts);
	DOREPLIFETIME(ALivreurGameState, Available);
	DOREPLIFETIME(ALivreurGameState, Active);
	DOREPLIFETIME(ALivreurGameState, LastSummary);
}

void ALivreurGameState::MulticastNotify_Implementation(const FString& Message, FLinearColor Color)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController())
		{
			if (ALivreurHUD* HUD = Cast<ALivreurHUD>(PC->GetHUD()))
			{
				HUD->AddNotification(Message, Color);
			}
		}
	}
}

float ALivreurGameState::GetActiveElapsed() const
{
	return Active.IsValid() ? FMath::Max(0.f, (float)GetServerWorldTimeSeconds() - Active.StartServerTime) : 0.f;
}
