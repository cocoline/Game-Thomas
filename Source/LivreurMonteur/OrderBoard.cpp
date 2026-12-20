#include "OrderBoard.h"
#include "LivreurGameState.h"
#include "LivreurGameMode.h"
#include "LivreurCharacter.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

AOrderBoard::AOrderBoard()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	auto MakeBlock = [this](const TCHAR* Name, const FVector& Center, const FVector& Size)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(SceneRoot);
		LivreurStatics::ConfigureShape(C, EShape::Cube, Center, Size);
		C->SetCollisionProfileName(TEXT("BlockAll"));
		return C;
	};
	auto MakeText = [this](const TCHAR* Name, const FVector& Loc, float Size, const FColor& Color)
	{
		UTextRenderComponent* T = CreateDefaultSubobject<UTextRenderComponent>(Name);
		T->SetupAttachment(SceneRoot);
		T->SetRelativeLocation(Loc);
		LivreurStatics::SetupText(T, Size, Color);
		return T;
	};

	Frame = MakeBlock(TEXT("Frame"), FVector(0, 0, 200), FVector(10, 600, 310));
	Title = MakeText(TEXT("Title"), FVector(6, 0, 328), 26.f, FColor::White);
	Title->SetText(FText::FromString(TEXT("COMMANDES DU JOUR")));

	for (int32 i = 0; i < NumPanels; ++i)
	{
		const float Y = -190.f + i * 190.f;
		Panels.Add(MakeBlock(*FString::Printf(TEXT("Panel%d"), i), FVector(6, Y, 200), FVector(4, 180, 210)));
		UTextRenderComponent* T = MakeText(*FString::Printf(TEXT("PanelText%d"), i), FVector(9, Y, 296), 11.f, FColor(25, 25, 25));
		T->SetVerticalAlignment(EVRTA_TextTop);
		PanelTexts.Add(T);
	}

	AbandonButton = MakeBlock(TEXT("AbandonButton"), FVector(6, 0, 70), FVector(4, 260, 34));
	AbandonText = MakeText(TEXT("AbandonText"), FVector(9, 0, 70), 14.f, FColor::White);
	AbandonText->SetText(FText::FromString(TEXT("ABANDONNER LA COMMANDE")));
}

void AOrderBoard::BeginPlay()
{
	Super::BeginPlay();
	LivreurStatics::SetColor(Frame, LivreurData::SRGB(40, 45, 60));
	LivreurStatics::SetColor(AbandonButton, LivreurData::SRGB(190, 40, 30));
	for (UStaticMeshComponent* P : Panels)
	{
		LivreurStatics::SetColor(P, LivreurData::SRGB(245, 240, 220));
	}
	RefreshTexts();
}

void AOrderBoard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RefreshTimer -= DeltaSeconds;
	if (RefreshTimer <= 0.f)
	{
		RefreshTimer = 0.5f;
		RefreshTexts();
	}
}

void AOrderBoard::RefreshTexts()
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	for (int32 i = 0; i < NumPanels; ++i)
	{
		FString Txt = TEXT("\n\n(aucune commande)");
		if (GS && GS->Available.IsValidIndex(i))
		{
			const FLivreurContract& C = GS->Available[i];
			const FClientDef* Client = LivreurData::GetClient(C.ClientIndex);
			const FHouseDef* House = LivreurData::GetHouses().IsValidIndex(C.HouseIndex) ? &LivreurData::GetHouses()[C.HouseIndex] : nullptr;
			const int32 NumDemands = LivreurData::CountDemands(C.Demands);
			TArray<FString> Items;
			for (const FName& Id : C.Items)
			{
				if (const FFurnitureDef* Def = LivreurData::FindFurniture(Id))
				{
					Items.Add(FString(TEXT("- ")) + Def->Name);
				}
			}
			Txt = FString::Printf(TEXT("COMMANDE %c\n%s\n(%s)\n%s\n\n%s\n\nExigences :\n%s\n%s\n\nDélai : %s\nPaiement : %s"),
				TCHAR('A' + i),
				Client ? *Client->Name : TEXT("?"),
				Client && Client->Kind == EClientKind::Entreprise ? TEXT("Entreprise") : TEXT("Particulier"),
				House ? *House->Address : TEXT(""),
				*FString::Join(Items, TEXT("\n")),
				*LivreurData::DescribeDemands(C.Demands),
				NumDemands >= 3 ? TEXT("!!! CLIENT TRÈS EXIGEANT !!!") : (NumDemands > 0 ? TEXT("Client exigeant") : TEXT("")),
				C.TimeLimit > 0.f ? *LivreurStatics::FormatTime(C.TimeLimit) : TEXT("sans limite"),
				*LivreurStatics::FormatMoney(C.Reward));
		}
		PanelTexts[i]->SetText(FText::FromString(Txt));
	}
	const bool bActive = GS && GS->Active.IsValid();
	AbandonButton->SetVisibility(bActive);
	AbandonText->SetVisibility(bActive);
	Title->SetText(FText::FromString(bActive ? TEXT("COMMANDE EN COURS — terminez-la d'abord !") : TEXT("COMMANDES DU JOUR — choisissez-en une")));
}

int32 AOrderBoard::GetPanelIndex(const UPrimitiveComponent* Comp) const
{
	for (int32 i = 0; i < Panels.Num(); ++i)
	{
		if (Panels[i].Get() == Comp)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

FText AOrderBoard::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	if (!GS || !By || By->GetCarried())
	{
		return FText::GetEmpty();
	}
	if (Comp == AbandonButton.Get() && GS->Active.IsValid())
	{
		return FText::FromString(TEXT("E : Abandonner la commande en cours (réputation -0.3)"));
	}
	const int32 Index = GetPanelIndex(Comp);
	if (Index != INDEX_NONE && GS->Available.IsValidIndex(Index) && !GS->Active.IsValid())
	{
		const FClientDef* Client = LivreurData::GetClient(GS->Available[Index].ClientIndex);
		return FText::FromString(FString::Printf(TEXT("E : Accepter la commande de %s"), Client ? *Client->Name : TEXT("?")));
	}
	return FText::GetEmpty();
}

FText AOrderBoard::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const int32 Index = GetPanelIndex(Comp);
	if (GS && Index != INDEX_NONE && GS->Available.IsValidIndex(Index))
	{
		if (const FClientDef* Client = LivreurData::GetClient(GS->Available[Index].ClientIndex))
		{
			return FText::FromString(Client->Pitch);
		}
	}
	return FText::GetEmpty();
}

void AOrderBoard::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>();
	if (!GM)
	{
		return;
	}
	if (Comp == AbandonButton.Get())
	{
		GM->AbandonContract(By ? By->GetDisplayName() : FString());
		return;
	}
	const int32 Index = GetPanelIndex(Comp);
	if (Index != INDEX_NONE)
	{
		GM->AcceptContract(Index, By);
	}
}
