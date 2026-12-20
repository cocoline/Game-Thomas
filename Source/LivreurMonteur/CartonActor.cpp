#include "CartonActor.h"
#include "LivreurCharacter.h"
#include "LivreurGameMode.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

ACartonActor::ACartonActor()
{
	Box = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Box"));
	Box->SetupAttachment(Base);
	Tape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tape"));
	Tape->SetupAttachment(Base);
	Sticker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sticker"));
	Sticker->SetupAttachment(Base);
	LabelFront = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelFront"));
	LabelFront->SetupAttachment(Base);
	LabelBack = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelBack"));
	LabelBack->SetupAttachment(Base);

	LivreurStatics::ConfigureShape(Box, EShape::Cube, FVector(0, 0, 19), FVector(90, 60, 38));
	LivreurStatics::ConfigureShape(Tape, EShape::Cube, FVector(0, 0, 38.3f), FVector(90.5f, 8, 0.6f));
	LivreurStatics::ConfigureShape(Sticker, EShape::Cube, FVector(0, 0, 38.4f), FVector(14, 14, 0.6f));
	LivreurStatics::SetupText(LabelFront, 6.f, FColor(40, 30, 20));
	LivreurStatics::SetupText(LabelBack, 6.f, FColor(40, 30, 20));
}

void ACartonActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACartonActor, FurnitureId);
	DOREPLIFETIME(ACartonActor, Size);
	DOREPLIFETIME(ACartonActor, Damage);
	DOREPLIFETIME(ACartonActor, ItemIndex);
	DOREPLIFETIME(ACartonActor, CartonIndex);
	DOREPLIFETIME(ACartonActor, CartonCount);
}

void ACartonActor::InitCarton(int32 InContractId, FName InFurnitureId, int32 InItemIndex, int32 InCartonIndex, int32 InCartonCount)
{
	ContractId = InContractId;
	FurnitureId = InFurnitureId;
	ItemIndex = InItemIndex;
	CartonIndex = InCartonIndex;
	CartonCount = InCartonCount;
	if (const FFurnitureDef* Def = LivreurData::FindFurniture(FurnitureId))
	{
		Size = Def->CartonSize;
	}
}

void ACartonActor::BeginPlay()
{
	Super::BeginPlay();
	UpdateVisual();
}

void ACartonActor::OnRep_Visual()
{
	UpdateVisual();
}

void ACartonActor::UpdateVisual()
{
	const FVector S = LivreurData::GetCartonSize(Size);
	LivreurStatics::ConfigureShape(Box, EShape::Cube, FVector(0, 0, S.Z * 0.5f), S);
	LivreurStatics::ConfigureShape(Tape, EShape::Cube, FVector(0, 0, S.Z + 0.3f), FVector(S.X + 0.5f, 8.f, 0.6f));
	LivreurStatics::ConfigureShape(Sticker, EShape::Cube, FVector(S.X * 0.25f, S.Y * 0.25f, S.Z + 0.4f), FVector(14.f, 14.f, 0.6f));

	const float D = FMath::Clamp(Damage / 100.f, 0.f, 1.f);
	const FLinearColor Clean = LivreurData::SRGB(196, 150, 96);
	const FLinearColor Crushed = LivreurData::SRGB(95, 72, 50);
	LivreurStatics::SetColor(Box, FMath::Lerp(Clean, Crushed, D));
	LivreurStatics::SetColor(Tape, LivreurData::SRGB(210, 190, 140));
	LivreurStatics::SetColor(Sticker, D > 0.3f ? LivreurData::SRGB(220, 40, 30) : LivreurData::SRGB(240, 130, 20));

	const FFurnitureDef* Def = LivreurData::FindFurniture(FurnitureId);
	const FString Label = FString::Printf(TEXT("MEUBL'EXPRESS\n%s\nColis %d/%d"),
		Def ? *Def->Name : TEXT("?"), CartonIndex + 1, CartonCount);
	LabelFront->SetText(FText::FromString(Label));
	LabelBack->SetText(FText::FromString(Label));
	LabelFront->SetRelativeLocationAndRotation(FVector(S.X * 0.5f + 0.6f, 0.f, S.Z * 0.5f), FRotator::ZeroRotator);
	LabelBack->SetRelativeLocationAndRotation(FVector(-S.X * 0.5f - 0.6f, 0.f, S.Z * 0.5f), FRotator(0.f, 180.f, 0.f));
	const float TextSize = FMath::Clamp((float)S.Z * 0.22f, 4.f, 8.f);
	LabelFront->SetWorldSize(TextSize);
	LabelBack->SetWorldSize(TextSize);
}

void ACartonActor::AddDamage(float Amount)
{
	if (!HasAuthority() || Amount <= 0.f)
	{
		return;
	}
	Damage = FMath::Clamp(Damage + Amount, 0.f, 100.f);
	UpdateVisual();
	ForceNetUpdate();
}

FVector ACartonActor::GetHalfExtent() const
{
	return LivreurData::GetCartonSize(Size) * 0.5f;
}

FString ACartonActor::GetItemName() const
{
	return TEXT("le carton");
}

float ACartonActor::GetSpeedFactor() const
{
	switch (Size)
	{
	case ECartonSize::Petit: return 1.f;
	case ECartonSize::Moyen: return 0.85f;
	default:                 return 0.7f;
	}
}

FText ACartonActor::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const FFurnitureDef* Def = LivreurData::FindFurniture(FurnitureId);
	FString Txt = FString::Printf(TEXT("Carton : %s (colis %d/%d)"), Def ? *Def->Name : TEXT("?"), CartonIndex + 1, CartonCount);
	if (Damage > 0.5f)
	{
		Txt += FString::Printf(TEXT(" — abîmé à %d %%"), FMath::RoundToInt(Damage));
	}
	return FText::FromString(Txt);
}

bool ACartonActor::GetUseInfo(const ALivreurCharacter* By, ELivreurTool Tool, FText& OutText, float& OutDuration) const
{
	if (ItemState != EItemState::Libre)
	{
		return false;
	}
	if (Tool == ELivreurTool::Cutter)
	{
		OutText = FText::FromString(TEXT("Ouvrir le carton au cutter"));
		OutDuration = 0.8f;
	}
	else
	{
		OutText = FText::FromString(TEXT("Ouvrir le carton (plus rapide au cutter !)"));
		OutDuration = 2.6f;
	}
	return true;
}

void ACartonActor::Use(ALivreurCharacter* By, ELivreurTool Tool)
{
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->UnboxCarton(this, By);
	}
}
