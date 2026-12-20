#include "LivreurPlayerState.h"
#include "LivreurCharacter.h"
#include "Net/UnrealNetwork.h"

void ALivreurPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALivreurPlayerState, Appearance);
	DOREPLIFETIME(ALivreurPlayerState, Deliveries);
	DOREPLIFETIME(ALivreurPlayerState, StepsBuilt);
	DOREPLIFETIME(ALivreurPlayerState, Mistakes);
}

void ALivreurPlayerState::SetAppearance(const FLivreurAppearance& InAppearance)
{
	Appearance = InAppearance;
	Appearance.Name = Appearance.Name.TrimStartAndEnd().Left(20);
	if (Appearance.Name.IsEmpty())
	{
		Appearance.Name = TEXT("Livreur");
	}
	SetPlayerName(Appearance.Name);
	OnRep_Appearance();
	ForceNetUpdate();
}

void ALivreurPlayerState::OnRep_Appearance()
{
	if (ALivreurCharacter* Char = Cast<ALivreurCharacter>(GetPawn()))
	{
		Char->RefreshAppearance();
	}
}
