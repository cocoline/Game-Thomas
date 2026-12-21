#include "Dumpster.h"
#include "LivreurCharacter.h"
#include "LivreurGameMode.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "PackagingActor.h"
#include "LivreurGameState.h"
#include "LivreurAudio.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

namespace
{
	// Benne : longueur le long de Y, l'ouverture est en haut, le panneau regarde vers +X.
	const float DbLength = 380.f;
	const float DbDepth = 220.f;
	const float DbHeight = 170.f;
	const int32 DbMaxFill = 8;

	const TCHAR* DbLabel(EPackagingKind Kind)
	{
		return Kind == EPackagingKind::Plastique ? TEXT("PLASTIQUE") : TEXT("CARTON");
	}
}

ADumpster::ADumpster()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	auto Part = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(SceneRoot);
		return C;
	};
	Body = Part(TEXT("Body"));
	SlopeFront = Part(TEXT("SlopeFront"));
	SlopeBack = Part(TEXT("SlopeBack"));
	Rim = Part(TEXT("Rim"));
	Content = Part(TEXT("Content"));
	SignBoard = Part(TEXT("SignBoard"));

	// Caisse principale + deux pans inclinés aux extrémités (silhouette de benne de chantier)
	LivreurStatics::ConfigureShape(Body, EShape::Cube, FVector(0, 0, DbHeight * 0.5f + 10.f), FVector(DbDepth, DbLength - 120.f, DbHeight));
	LivreurStatics::ConfigureShape(SlopeFront, EShape::Cube, FVector(0, DbLength * 0.5f - 62.f, DbHeight * 0.5f + 20.f), FVector(DbDepth, 20.f, DbHeight * 1.08f), FRotator(0.f, 0.f, 25.f));
	LivreurStatics::ConfigureShape(SlopeBack, EShape::Cube, FVector(0, -DbLength * 0.5f + 62.f, DbHeight * 0.5f + 20.f), FVector(DbDepth, 20.f, DbHeight * 1.08f), FRotator(0.f, 0.f, -25.f));
	LivreurStatics::ConfigureShape(Rim, EShape::Cube, FVector(0, 0, DbHeight + 14.f), FVector(DbDepth + 12.f, DbLength - 40.f, 8.f));
	LivreurStatics::ConfigureShape(Content, EShape::Cube, FVector(0, 0, DbHeight + 4.f), FVector(DbDepth - 30.f, DbLength - 150.f, 10.f));
	// Panneau sur un mât, côté +X (face au joueur qui arrive du dépôt)
	LivreurStatics::ConfigureShape(SignBoard, EShape::Cube, FVector(DbDepth * 0.5f + 6.f, 0, DbHeight + 85.f), FVector(6.f, 200.f, 90.f));

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SignText"));
	SignText->SetupAttachment(SceneRoot);
	SignText->SetRelativeLocation(FVector(DbDepth * 0.5f + 10.f, 0, DbHeight + 85.f));
	LivreurStatics::SetupText(SignText, 30.f, FColor::White);

	SideText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SideText"));
	SideText->SetupAttachment(SceneRoot);
	SideText->SetRelativeLocation(FVector(DbDepth * 0.5f + 2.f, 0, DbHeight * 0.5f + 10.f));
	LivreurStatics::SetupText(SideText, 17.f, FColor::White);
}

void ADumpster::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADumpster, Accepts);
	DOREPLIFETIME(ADumpster, Filled);
}

void ADumpster::BeginPlay()
{
	Super::BeginPlay();
	ApplyLook();
}

void ADumpster::OnRep_Accepts()
{
	ApplyLook();
}

void ADumpster::OnRep_Filled()
{
	ApplyLook();
}

void ADumpster::ApplyLook()
{
	using namespace LivreurStatics;
	const bool bPlastic = Accepts == EPackagingKind::Plastique;
	const FLinearColor Main = bPlastic ? LivreurData::SRGB(250, 200, 30) : LivreurData::SRGB(40, 100, 200);
	const FLinearColor Dark = bPlastic ? LivreurData::SRGB(200, 150, 20) : LivreurData::SRGB(25, 65, 140);
	SetColor(Body, Main);
	SetColor(SlopeFront, Dark);
	SetColor(SlopeBack, Dark);
	SetColor(Rim, LivreurData::SRGB(60, 62, 70));
	SetColor(SignBoard, Dark);

	// Contenu visible : le niveau monte à chaque tas jeté
	const float Fill = FMath::Clamp((float)Filled / DbMaxFill, 0.f, 1.f);
	Content->SetVisibility(Filled > 0);
	ConfigureShape(Content, EShape::Cube, FVector(0, 0, 30.f + Fill * (DbHeight - 20.f)), FVector(DbDepth - 30.f, DbLength - 150.f, 10.f + Fill * 30.f));
	SetColor(Content, bPlastic ? LivreurData::SRGB(200, 230, 250) : LivreurData::SRGB(175, 135, 85));

	SetText3D(SignText, bPlastic ? TEXT("PLASTIQUE") : TEXT("CARTON"));
	SetText3D(SideText, bPlastic ? TEXT("Film, bulles, polystyrène") : TEXT("Cartons vides aplatis"));
}

void ADumpster::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Le camion de collecte passe (hors champ) : la benne pleine se vide au bout d'un moment.
	if (HasAuthority() && Filled > 0)
	{
		EmptyTimer += DeltaSeconds;
		if (EmptyTimer > (Filled >= DbMaxFill ? 20.f : 240.f))
		{
			EmptyTimer = 0.f;
			Filled = 0;
			ApplyLook();
		}
	}
}

FText ADumpster::GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	if (By && Cast<APackagingActor>(By->GetCarried()))
	{
		return FText::FromString(FString::Printf(TEXT("E : Jeter dans la benne %s"), DbLabel(Accepts)));
	}
	return FText::GetEmpty();
}

FText ADumpster::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const int32 Value = LivreurProgress::RecycleValue(GS ? GS->GetUpgrade(EUpgradeKind::Depot) : 0);
	return FText::FromString(FString::Printf(TEXT("Benne %s — bon tri : +%d €, erreur de tri : -%d €"), DbLabel(Accepts), Value, Value));
}

void ADumpster::Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp)
{
	if (!By)
	{
		return;
	}
	APackagingActor* Pack = Cast<APackagingActor>(By->GetCarried());
	if (!Pack)
	{
		return;
	}
	const bool bGood = Pack->GetKind() == Accepts;
	By->Server_ReleaseCarried();
	Pack->Destroy();
	Filled = FMath::Min(Filled + 1, DbMaxFill);
	EmptyTimer = 0.f;
	ApplyLook();
	ForceNetUpdate();

	const ALivreurGameState* GS = GetWorld()->GetGameState<ALivreurGameState>();
	const int32 Value = LivreurProgress::RecycleValue(GS ? GS->GetUpgrade(EUpgradeKind::Depot) : 0);
	ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>();
	if (bGood)
	{
		LivreurAudio::PlayAll(this, ELivreurSound::Recycle, GetActorLocation());
		if (GM) { GM->AddMoney(Value, FString::Printf(TEXT("Tri %s"), Accepts == EPackagingKind::Plastique ? TEXT("plastique") : TEXT("carton"))); }
	}
	else
	{
		LivreurAudio::PlayAll(this, ELivreurSound::StepWrong, GetActorLocation());
		By->NotifyOwner(FString::Printf(TEXT("Erreur de tri ! %s ne va pas dans la benne %s."),
			Pack->GetKind() == EPackagingKind::Plastique ? TEXT("Le plastique") : TEXT("Le carton"), DbLabel(Accepts)), FLinearColor(1.f, 0.35f, 0.3f));
		if (GM) { GM->AddMoney(-Value, TEXT("Amende pour erreur de tri")); }
	}
}
