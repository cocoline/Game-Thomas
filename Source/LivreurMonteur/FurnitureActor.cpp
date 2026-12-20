#include "FurnitureActor.h"
#include "LivreurCharacter.h"
#include "LivreurGameMode.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "PlacementMarker.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

AFurnitureActor::AFurnitureActor()
{
}

void AFurnitureActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFurnitureActor, FurnitureId);
	DOREPLIFETIME(AFurnitureActor, ItemIndex);
	DOREPLIFETIME(AFurnitureActor, StepsDone);
	DOREPLIFETIME(AFurnitureActor, CartonsUnpacked);
	DOREPLIFETIME(AFurnitureActor, CartonsNeeded);
	DOREPLIFETIME(AFurnitureActor, Mistakes);
	DOREPLIFETIME(AFurnitureActor, CartonDamageTotal);
	DOREPLIFETIME(AFurnitureActor, PlacementError);
	DOREPLIFETIME(AFurnitureActor, bDelivered);
}

void AFurnitureActor::InitFurniture(int32 InContractId, FName InFurnitureId, int32 InItemIndex, int32 InCartonsNeeded)
{
	ContractId = InContractId;
	FurnitureId = InFurnitureId;
	ItemIndex = InItemIndex;
	CartonsNeeded = FMath::Max(1, InCartonsNeeded);
}

void AFurnitureActor::BeginPlay()
{
	Super::BeginPlay();
	BuildParts();
}

const FFurnitureDef* AFurnitureActor::GetDef() const
{
	return LivreurData::FindFurniture(FurnitureId);
}

int32 AFurnitureActor::GetNumSteps() const
{
	const FFurnitureDef* Def = GetDef();
	return Def ? Def->Parts.Num() : 0;
}

bool AFurnitureActor::IsAssembled() const
{
	const int32 N = GetNumSteps();
	return N > 0 && StepsDone >= N;
}

bool AFurnitureActor::IsReadyToAssemble() const
{
	return !IsAssembled() && CartonsUnpacked >= CartonsNeeded && ItemState == EItemState::Libre;
}

float AFurnitureActor::GetAverageCartonDamage() const
{
	return CartonsUnpacked > 0 ? CartonDamageTotal / CartonsUnpacked : 0.f;
}

void AFurnitureActor::AddCarton(float CartonDamage)
{
	CartonsUnpacked = FMath::Min(CartonsUnpacked + 1, CartonsNeeded);
	CartonDamageTotal += CartonDamage;
	UpdatePartVisuals();
	ForceNetUpdate();
}

void AFurnitureActor::SetDelivered()
{
	bDelivered = true;
	ForceNetUpdate();
}

void AFurnitureActor::OnRep_FurnitureId()
{
	BuildParts();
}

void AFurnitureActor::OnRep_Progress()
{
	UpdatePartVisuals();
}

void AFurnitureActor::BuildParts()
{
	const FFurnitureDef* Def = GetDef();
	if (!Def || Parts.Num() > 0)
	{
		return;
	}
	for (const FFurniturePartDef& Part : Def->Parts)
	{
		UStaticMeshComponent* C = LivreurStatics::AddShape(this, Base, Part.Shape, Part.Center, Part.Size, Part.Color, true);
		Parts.Add(C);
	}
	UpdatePartVisuals();
	ApplyStateCollision();
}

void AFurnitureActor::UpdatePartVisuals()
{
	const FFurnitureDef* Def = GetDef();
	if (!Def || Parts.Num() != Def->Parts.Num())
	{
		return;
	}
	// Les pièces pas encore montées sont empilées à plat devant le meuble (la "pile du kit").
	const float PileX = Def->HalfExtent.X + 45.f;
	float PileZ = 0.f;
	const int32 Visible = (CartonsUnpacked >= CartonsNeeded) ? Def->Parts.Num()
		: FMath::CeilToInt(Def->Parts.Num() * (float)CartonsUnpacked / (float)CartonsNeeded);

	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const FFurniturePartDef& Part = Def->Parts[i];
		UStaticMeshComponent* C = Parts[i];
		if (!C)
		{
			continue;
		}
		if (i < StepsDone)
		{
			LivreurStatics::ConfigureShape(C, Part.Shape, Part.Center, Part.Size);
			C->SetVisibility(true);
		}
		else
		{
			// Dimensions triées : la plus fine à la verticale.
			TArray<float> Dims = { (float)Part.Size.X, (float)Part.Size.Y, (float)Part.Size.Z };
			Dims.Sort([](float A, float B) { return A > B; });
			const float Len = FMath::Min(Dims[0], 140.f);
			const FVector Flat(FMath::Min(Dims[1], 70.f), Len, Dims[2]);
			LivreurStatics::ConfigureShape(C, Part.Shape == EShape::Sphere ? EShape::Sphere : EShape::Cube,
				FVector(PileX, 0.f, PileZ + Flat.Z * 0.5f), Flat);
			PileZ += Flat.Z;
			C->SetVisibility(i < Visible);
		}
	}
}

FVector AFurnitureActor::GetHalfExtent() const
{
	const FFurnitureDef* Def = GetDef();
	return Def ? Def->HalfExtent : FVector(40.f);
}

FString AFurnitureActor::GetItemName() const
{
	const FFurnitureDef* Def = GetDef();
	return Def ? Def->Name : FString(TEXT("le meuble"));
}

float AFurnitureActor::GetSpeedFactor() const
{
	const FFurnitureDef* Def = GetDef();
	return Def ? Def->SpeedFactor : 0.8f;
}

bool AFurnitureActor::CanPickUp(const ALivreurCharacter* By) const
{
	return !bDelivered && IsAssembled() && Super::CanPickUp(By);
}

void AFurnitureActor::OnPickedUp(ALivreurCharacter* By)
{
	if (APlacementMarker* M = Marker.Get())
	{
		M->SetFilled(false);
	}
	Marker.Reset();
	PlacementError = 0.f;
}

void AFurnitureActor::OnDropped(ALivreurCharacter* By)
{
	if (ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>())
	{
		GM->OnFurnitureDropped(this, By);
	}
}

FText AFurnitureActor::GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const
{
	const FFurnitureDef* Def = GetDef();
	if (!Def)
	{
		return FText::GetEmpty();
	}
	if (bDelivered)
	{
		return FText::FromString(FString::Printf(TEXT("%s — livré, le client l'adore."), *Def->Name));
	}
	if (IsAssembled())
	{
		return FText::FromString(FString::Printf(TEXT("%s — monté%s"), *Def->Name,
			ItemState == EItemState::Place ? TEXT(" et installé") : TEXT(", à installer sur son emplacement")));
	}
	if (CartonsUnpacked < CartonsNeeded)
	{
		return FText::FromString(FString::Printf(TEXT("Kit %s — il manque des cartons (%d/%d ouverts)"), *Def->Name, CartonsUnpacked, CartonsNeeded));
	}
	return FText::FromString(FString::Printf(TEXT("Kit %s — étape %d/%d"), *Def->Name, StepsDone + 1, Def->Parts.Num()));
}

bool AFurnitureActor::GetUseInfo(const ALivreurCharacter* By, ELivreurTool Tool, FText& OutText, float& OutDuration) const
{
	if (!IsReadyToAssemble())
	{
		return false;
	}
	const FFurnitureDef* Def = GetDef();
	if (!Def || !Def->Parts.IsValidIndex(StepsDone))
	{
		return false;
	}
	OutText = FText::FromString(LivreurData::GetStepText(Def->Parts[StepsDone], StepsDone));
	// La durée ne dépend pas de l'outil choisi : impossible de deviner le bon outil ainsi.
	OutDuration = 1.3f;
	return true;
}

void AFurnitureActor::Use(ALivreurCharacter* By, ELivreurTool Tool)
{
	if (!HasAuthority() || !IsReadyToAssemble())
	{
		return;
	}
	const FFurnitureDef* Def = GetDef();
	if (!Def || !Def->Parts.IsValidIndex(StepsDone))
	{
		return;
	}
	ALivreurGameMode* GM = GetWorld()->GetAuthGameMode<ALivreurGameMode>();
	const ELivreurTool Expected = Def->Parts[StepsDone].Tool;
	if (Tool == Expected)
	{
		++StepsDone;
		UpdatePartVisuals();
		if (GM)
		{
			GM->OnAssemblyStep(this, By, true);
		}
	}
	else
	{
		++Mistakes;
		if (GM)
		{
			GM->OnAssemblyStep(this, By, false);
		}
	}
	ForceNetUpdate();
}
