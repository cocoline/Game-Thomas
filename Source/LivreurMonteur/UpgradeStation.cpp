#include "UpgradeStation.h"
#include "LivreurCharacter.h"
#include "LivreurGameMode.h"
#include "LivreurGameState.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

namespace
{
	/** Coupe un texte en lignes d'au plus MaxChars caractères (les textes 3D ne passent pas à la ligne seuls). */
	FString UsWrap(const FString& In, int32 MaxChars)
	{
		TArray<FString> Words;
		In.ParseIntoArray(Words, TEXT(" "));
		FString Out, Line;
		for (const FString& W : Words)
		{
			if (!Line.IsEmpty() && Line.Len() + 1 + W.Len() > MaxChars)
			{
				Out += Line + TEXT("\n");
				Line.Reset();
			}
			Line += Line.IsEmpty() ? W : TEXT(" ") + W;
		}
		return Out + Line;
	}
}

AUpgradeStation::AUpgradeStation()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.5f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	// Repère local : la borne regarde vers +X.
	Console = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Console"));
	Console->SetupAttachment(SceneRoot);
	LivreurStatics::ConfigureShape(Console, EShape::Cube, FVector(0, 0, 60), FVector(70, 160, 120));

	Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Screen"));
	Screen->SetupAttachment(SceneRoot);
	LivreurStatics::ConfigureShape(Screen, EShape::Cube, FVector(10, 0, 175), FVector(8, 170, 110), FRotator(-12, 0, 0));

	ScreenText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ScreenText"));
	ScreenText->SetupAttachment(SceneRoot);
	ScreenText->SetRelativeLocationAndRotation(FVector(16, 0, 176), FRotator(-12, 0, 0));
	LivreurStatics::SetupText(ScreenText, 9.f, FColor::White);
}

void AUpgradeStation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AUpgradeStation, Kind);
}

void AUpgradeStation::BeginPlay()
{
	Super::BeginPlay();
	Build();
}

void AUpgradeStation::OnRep_Kind()
{
	bBuilt = false;
	Build();
}

void AUpgradeStation::Build()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;
	FLinearColor Color = LivreurData::SRGB(240, 120, 20);
	if (Kind == EUpgradeKind::Camion) { Color = LivreurData::SRGB(30, 110, 200); }
	if (Kind == EUpgradeKind::Depot) { Color = LivreurData::SRGB(60, 160, 60); }
	LivreurStatics::SetColor(Console, Color);
	LivreurStatics::SetColor(Screen, LivreurData::SRGB(20, 24, 30));
	RefreshText();
}

void AUpgradeStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_DedicatedServer)
	{
		RefreshText();
	}
}

void AUpgradeStation::RefreshText()
{
	const ALivreurGameState* GS = GetWorld() ? GetWorld()->GetGameState<ALivreurGameState>() : nullptr;
	const int32 Tier = GS ? GS->GetUpgrade(Kind) : 0;
	FString Txt = FString::Printf(TEXT("AMÉLIORATION : %s\nNiveau actuel : %d / %d\n"),
		*LivreurProgress::UpgradeName(Kind).ToUpper(), Tier, LivreurProgress::NumTiers());
	if (Tier >= LivreurProgress::NumTiers())
	{
		Txt += TEXT("\nAu maximum !");
	}
	else
	{
		const int32 Next = Tier + 1;
		const int32 Req = LivreurProgress::TierRequiredLevel(Kind, Next);
		Txt += FString::Printf(TEXT("\nProchain : %s\nPrix : %s\n%s"),
			*UsWrap(LivreurProgress::TierDescription(Kind, Next), 32),
			*LivreurStatics::FormatMoney(LivreurProgress::TierCost(Kind, Next)),
			(GS && GS->TeamLevel >= Req) ? TEXT("Disponible") : *FString::Printf(TEXT("Niveau d'équipe %d requis"), Req));
	}
	ScreenText->SetText(FText::FromString(Txt));
}

FText AUpgradeStation::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	if (!GS || !By || By->GetCarried())
	{
		return FText::GetEmpty();
	}
	const int32 Next = GS->GetUpgrade(Kind) + 1;
	if (Next > LivreurProgress::NumTiers() || GS->TeamLevel < LivreurProgress::TierRequiredLevel(Kind, Next))
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("E : Acheter %s niveau %d (%s)"), *LivreurProgress::UpgradeName(Kind), Next,
		*LivreurStatics::FormatMoney(LivreurProgress::TierCost(Kind, Next))));
}

FText AUpgradeStation::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const int32 Tier = GS ? GS->GetUpgrade(Kind) : 0;
	if (Tier >= LivreurProgress::NumTiers())
	{
		return FText::FromString(FString::Printf(TEXT("%s : amélioration au maximum"), *LivreurProgress::UpgradeName(Kind)));
	}
	const int32 Req = LivreurProgress::TierRequiredLevel(Kind, Tier + 1);
	if (GS && GS->TeamLevel < Req)
	{
		return FText::FromString(FString::Printf(TEXT("%s niveau %d : débloqué au niveau d'équipe %d"), *LivreurProgress::UpgradeName(Kind), Tier + 1, Req));
	}
	return FText::FromString(LivreurProgress::TierDescription(Kind, Tier + 1));
}

void AUpgradeStation::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->BuyUpgrade(Kind, By);
	}
}
