#include "LivreurStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

UStaticMesh* LivreurStatics::GetShapeMesh(EShape Shape)
{
	const TCHAR* Path = TEXT("/Engine/BasicShapes/Cube.Cube");
	switch (Shape)
	{
	case EShape::Cylindre: Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
	case EShape::Sphere:   Path = TEXT("/Engine/BasicShapes/Sphere.Sphere"); break;
	case EShape::Cone:     Path = TEXT("/Engine/BasicShapes/Cone.Cone"); break;
	default: break;
	}
	return LoadObject<UStaticMesh>(nullptr, Path);
}

UMaterialInterface* LivreurStatics::GetBaseMaterial()
{
	return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}

void LivreurStatics::SetColor(UPrimitiveComponent* Comp, const FLinearColor& Color)
{
	if (!Comp)
	{
		return;
	}
	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Comp->GetMaterial(0));
	if (!MID)
	{
		UMaterialInterface* Base = GetBaseMaterial();
		if (!Base)
		{
			return;
		}
		MID = UMaterialInstanceDynamic::Create(Base, Comp);
		Comp->SetMaterial(0, MID);
	}
	MID->SetVectorParameterValue(TEXT("Color"), Color);
}

void LivreurStatics::ConfigureShape(UStaticMeshComponent* Comp, EShape Shape, const FVector& Center, const FVector& SizeCm, const FRotator& Rotation)
{
	if (!Comp)
	{
		return;
	}
	Comp->SetStaticMesh(GetShapeMesh(Shape));
	Comp->SetRelativeLocation(Center);
	Comp->SetRelativeRotation(Rotation);
	Comp->SetRelativeScale3D(SizeCm / 100.f);
}

UStaticMeshComponent* LivreurStatics::AddShape(AActor* Owner, USceneComponent* Parent, EShape Shape, const FVector& Center, const FVector& SizeCm,
	const FLinearColor& Color, bool bCollision, const FRotator& Rotation)
{
	if (!Owner)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner);
	Comp->SetMobility(EComponentMobility::Movable);
	ConfigureShape(Comp, Shape, Center, SizeCm, Rotation);
	if (bCollision)
	{
		Comp->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		DisableCollision(Comp);
	}
	Comp->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
	Comp->RegisterComponent();
	Owner->AddInstanceComponent(Comp);
	SetColor(Comp, Color);
	return Comp;
}

void LivreurStatics::SetupText(UTextRenderComponent* Text, float WorldSize, const FColor& Color)
{
	if (!Text)
	{
		return;
	}
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetWorldSize(WorldSize);
	Text->SetTextRenderColor(Color);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);
	Text->ComponentTags.AddUnique(TEXT("NoCol"));
}

UTextRenderComponent* LivreurStatics::AddText(AActor* Owner, USceneComponent* Parent, const FString& Text, const FVector& Location,
	const FRotator& Rotation, float WorldSize, const FColor& Color)
{
	if (!Owner)
	{
		return nullptr;
	}
	UTextRenderComponent* Comp = NewObject<UTextRenderComponent>(Owner);
	Comp->SetMobility(EComponentMobility::Movable);
	SetupText(Comp, WorldSize, Color);
	Comp->SetText(FText::FromString(Text));
	Comp->SetRelativeLocationAndRotation(Location, Rotation);
	Comp->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
	Comp->RegisterComponent();
	Owner->AddInstanceComponent(Comp);
	return Comp;
}

void LivreurStatics::DisableCollision(UPrimitiveComponent* Comp)
{
	if (Comp)
	{
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->SetCanEverAffectNavigation(false);
	}
}

FString LivreurStatics::FormatTime(float Seconds)
{
	const int32 Total = FMath::Max(0, FMath::FloorToInt(Seconds));
	return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
}

FString LivreurStatics::FormatMoney(int32 Amount)
{
	FString Digits = FString::FromInt(FMath::Abs(Amount));
	FString Out;
	int32 Count = 0;
	for (int32 i = Digits.Len() - 1; i >= 0; --i)
	{
		Out.InsertAt(0, Digits[i]);
		if (++Count % 3 == 0 && i > 0)
		{
			Out.InsertAt(0, TEXT(' '));
		}
	}
	if (Amount < 0)
	{
		Out.InsertAt(0, TEXT('-'));
	}
	return Out + TEXT(" €");
}
