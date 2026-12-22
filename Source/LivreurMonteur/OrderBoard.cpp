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
	PrimaryActorTick.TickInterval = 0.5f; // le tableau ne se rafraîchit que 2 fois par seconde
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

	// Grand tableau (960 x 470) pour que les bons restent lisibles de loin.
	Frame = MakeBlock(TEXT("Frame"), FVector(0, 0, 255), FVector(10, 960, 470));
	Title = MakeText(TEXT("Title"), FVector(6, 0, 520), 30.f, FColor::White);
	LivreurStatics::SetText3D(Title, TEXT("COMMANDES DU JOUR"));

	for (int32 i = 0; i < NumPanels; ++i)
	{
		const float Y = -315.f + i * 315.f;
		Panels.Add(MakeBlock(*FString::Printf(TEXT("Panel%d"), i), FVector(6, Y, 305), FVector(4, 300, 330)));
		UTextRenderComponent* T = MakeText(*FString::Printf(TEXT("PanelText%d"), i), FVector(9, Y, 462), 14.f, FColor(20, 20, 25));
		T->SetVerticalAlignment(EVRTA_TextTop);
		PanelTexts.Add(T);
	}

	PlannedText = MakeText(TEXT("PlannedText"), FVector(9, 0, 118), 14.f, FColor(255, 215, 120));

	AbandonButton = MakeBlock(TEXT("AbandonButton"), FVector(6, 0, 62), FVector(4, 320, 40));
	AbandonText = MakeText(TEXT("AbandonText"), FVector(9, 0, 62), 17.f, FColor::White);
	LivreurStatics::SetText3D(AbandonText, TEXT("ABANDONNER LA COMMANDE"));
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
	constexpr int32 Wrap = 31;
	for (int32 i = 0; i < NumPanels; ++i)
	{
		FString Txt = TEXT("\n\n(aucune commande)");
		if (GS && GS->Available.IsValidIndex(i))
		{
			const FLivreurContract& C = GS->Available[i];
			const FClientDef* Client = LivreurData::GetClient(C.ClientIndex);
			const FHouseDef* House = LivreurData::GetHouses().IsValidIndex(C.HouseIndex) ? &LivreurData::GetHouses()[C.HouseIndex] : nullptr;
			const int32 NumDemands = LivreurData::CountDemands(C.Demands);
			TArray<FString> Lines;
			Lines.Add(FString::Printf(TEXT("COMMANDE %c"), TCHAR('A' + i)));
			Lines.Add(LivreurStatics::WrapText(Client ? Client->Name : FString(TEXT("?")), Wrap));
			Lines.Add(LivreurStatics::WrapText(FString::Printf(TEXT("%s - %s"),
				Client && Client->Kind == EClientKind::Entreprise ? TEXT("Entreprise") : TEXT("Particulier"),
				House ? *House->Address : TEXT("")), Wrap));
			if (C.OrderNumber > 1)
			{
				Lines.Add(FString::Printf(TEXT("* CLIENT FIDÈLE (%de commande) *"), C.OrderNumber));
			}
			Lines.Add(TEXT(""));
			for (const FName& Id : C.Items)
			{
				if (const FFurnitureDef* Def = LivreurData::FindFurniture(Id))
				{
					Lines.Add(LivreurStatics::WrapText(FString(TEXT("- ")) + Def->Name, Wrap));
				}
			}
			Lines.Add(TEXT(""));
			Lines.Add(LivreurStatics::WrapText(FString(TEXT("Exigences : ")) + LivreurData::DescribeDemands(C.Demands), Wrap));
			if (NumDemands >= 3) { Lines.Add(TEXT("!!! TRÈS EXIGEANT !!!")); }
			Lines.Add(TEXT(""));
			Lines.Add(FString::Printf(TEXT("Délai : %s"), C.TimeLimit > 0.f ? *LivreurStatics::FormatTime(C.TimeLimit) : TEXT("sans limite")));
			Lines.Add(FString::Printf(TEXT("Paiement : %s"), *LivreurStatics::FormatMoney(C.Reward)));
			Txt = FString::Join(Lines, TEXT("\n"));
		}
		LivreurStatics::SetText3D(PanelTexts[i], Txt);
	}

	// Commandes promises par les clients fidèles
	FString Planned;
	if (GS && GS->Planned.Num() > 0)
	{
		TArray<FString> Parts;
		for (const FLivreurPlannedOrder& P : GS->Planned)
		{
			if (const FClientDef* Client = LivreurData::GetClient(P.ClientIndex))
			{
				Parts.Add(P.Day <= GS->Day ? FString::Printf(TEXT("%s (aujourd'hui)"), *Client->Name)
					: FString::Printf(TEXT("%s (jour %d)"), *Client->Name, P.Day));
			}
			if (Parts.Num() >= 4) { break; }
		}
		Planned = FString(TEXT("Prochaines commandes : ")) + FString::Join(Parts, TEXT(", "));
	}
	LivreurStatics::SetText3D(PlannedText, Planned);

	const bool bActive = GS && GS->Active.IsValid();
	AbandonButton->SetVisibility(bActive);
	AbandonText->SetVisibility(bActive);
	LivreurStatics::SetText3D(Title, FString::Printf(TEXT("%s  -  Jour %d"),
		bActive ? TEXT("COMMANDE EN COURS : terminez-la d'abord !") : TEXT("COMMANDES DU JOUR : choisissez-en une"), GS ? GS->Day : 1));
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
