#include "LivreurPlayerState.h"
#include "LivreurCharacter.h"
#include "LivreurData.h"
#include "Net/UnrealNetwork.h"

void ALivreurPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALivreurPlayerState, Appearance);
	DOREPLIFETIME(ALivreurPlayerState, Deliveries);
	DOREPLIFETIME(ALivreurPlayerState, StepsBuilt);
	DOREPLIFETIME(ALivreurPlayerState, Mistakes);
	DOREPLIFETIME(ALivreurPlayerState, Level);
	DOREPLIFETIME(ALivreurPlayerState, XP);
}

int32 ALivreurPlayerState::AddXP(int32 Amount)
{
	int32 Gained = 0;
	XP += FMath::Max(0, Amount);
	while (Level < LivreurProgress::MaxLevel() && XP >= LivreurProgress::XPToNext(Level))
	{
		XP -= LivreurProgress::XPToNext(Level);
		++Level;
		++Gained;
	}
	if (Level >= LivreurProgress::MaxLevel())
	{
		XP = 0;
	}
	ForceNetUpdate();
	return Gained;
}

void ALivreurPlayerState::SetProgress(int32 InLevel, int32 InXP)
{
	Level = FMath::Clamp(InLevel, 1, LivreurProgress::MaxLevel());
	XP = FMath::Clamp(InXP, 0, LivreurProgress::XPToNext(Level) - 1);
	bProgressReceived = true;
	ForceNetUpdate();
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
