#include "LivreurGameState.h"
#include "LivreurHUD.h"
#include "LivreurAudio.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

ALivreurGameState::ALivreurGameState()
{
	SetNetUpdateFrequency(10.f);
	Upgrades.Init(0, (int32)EUpgradeKind::Count);
}

int32 ALivreurGameState::GetUpgrade(EUpgradeKind Kind) const
{
	return Upgrades.IsValidIndex((int32)Kind) ? Upgrades[(int32)Kind] : 0;
}

void ALivreurGameState::MulticastSound_Implementation(ELivreurSound Sound, FVector_NetQuantize Location, bool b2D)
{
	LivreurAudio::Play(this, Sound, Location, b2D);
}

void ALivreurGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALivreurGameState, Money);
	DOREPLIFETIME(ALivreurGameState, Reputation);
	DOREPLIFETIME(ALivreurGameState, Day);
	DOREPLIFETIME(ALivreurGameState, Planned);
	DOREPLIFETIME(ALivreurGameState, CompletedContracts);
	DOREPLIFETIME(ALivreurGameState, Available);
	DOREPLIFETIME(ALivreurGameState, Active);
	DOREPLIFETIME(ALivreurGameState, LastSummary);
	DOREPLIFETIME(ALivreurGameState, Difficulty);
	DOREPLIFETIME(ALivreurGameState, TeamLevel);
	DOREPLIFETIME(ALivreurGameState, UnlockedDistricts);
	DOREPLIFETIME(ALivreurGameState, Upgrades);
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
