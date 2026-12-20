#include "LivreurStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"
#include "Engine/Texture.h"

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

FString LivreurStatics::Sanitize3D(const FString& In)
{
	FString Out;
	Out.Reserve(In.Len() + 8);
	for (const TCHAR Ch : In)
	{
		switch (Ch)
		{
		case 0x20AC: Out += TEXT("EUR"); break;          // €
		case 0x2014: case 0x2013: case 0x2212: Out += TEXT("-"); break; // — – −
		case 0x2026: Out += TEXT("..."); break;          // …
		case 0x2019: case 0x2018: Out += TEXT("'"); break;
		case 0x201C: case 0x201D: case 0x00AB: case 0x00BB: Out += TEXT("\""); break; // “ ” « »
		case 0x0153: Out += TEXT("oe"); break;           // œ
		case 0x0152: Out += TEXT("OE"); break;           // Œ
		case 0x00D7: Out += TEXT("x"); break;            // ×
		case 0x2022: case 0x00B7: Out += TEXT("-"); break; // • ·
		case 0x00A0: case 0x202F: Out += TEXT(" "); break; // espaces insécables
		default:
			if (Ch < 0x0100) { Out.AppendChar(Ch); }
			break;
		}
	}
	return Out;
}

void LivreurStatics::SetText3D(UTextRenderComponent* Text, const FString& Str)
{
	if (Text)
	{
		Text->SetText(FText::FromString(Sanitize3D(Str)));
	}
}

FString LivreurStatics::WrapText(const FString& In, int32 MaxChars)
{
	TArray<FString> Paragraphs;
	In.ParseIntoArray(Paragraphs, TEXT("\n"), false);
	TArray<FString> OutLines;
	for (const FString& P : Paragraphs)
	{
		TArray<FString> Words;
		P.ParseIntoArray(Words, TEXT(" "));
		FString Line;
		for (const FString& W : Words)
		{
			if (!Line.IsEmpty() && Line.Len() + 1 + W.Len() > MaxChars)
			{
				OutLines.Add(Line);
				Line.Reset();
			}
			Line += Line.IsEmpty() ? W : FString(TEXT(" ")) + W;
		}
		OutLines.Add(Line);
	}
	return FString::Join(OutLines, TEXT("\n"));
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
	SetText3D(Comp, Text);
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

UMaterialInterface* LivreurStatics::GetGhostMaterial()
{
	static TWeakObjectPtr<UMaterialInterface> Cached;
	static bool bTried = false;
	if (!Cached.IsValid() && !bTried)
	{
		bTried = true;
		// Matériau translucide livré avec le moteur (utilisé par les widgets 3D) : paramètres
		// "TintColorAndOpacity" (couleur + opacité) et "SlateUI" (texture, ici blanche).
		static const TCHAR* Candidates[] = {
			TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"),
			TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent_OneSided.Widget3DPassThrough_Translucent_OneSided"),
		};
		for (const TCHAR* Path : Candidates)
		{
			if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Path))
			{
				Cached = M;
				break;
			}
		}
	}
	return Cached.Get();
}

bool LivreurStatics::ApplyGhost(UPrimitiveComponent* Comp, const FLinearColor& Color, float Opacity)
{
	UMaterialInterface* Ghost = GetGhostMaterial();
	if (!Comp || !Ghost)
	{
		return false;
	}
	static TWeakObjectPtr<UTexture> White;
	if (!White.IsValid())
	{
		White = LoadObject<UTexture>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Ghost, Comp);
	if (White.IsValid())
	{
		MID->SetTextureParameterValue(TEXT("SlateUI"), White.Get());
	}
	MID->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.f);
	// Matériau non éclairé : on éclaircit légèrement pour garder un rendu lisible.
	const FLinearColor Tint = FLinearColor::LerpUsingHSV(Color, FLinearColor::White, 0.15f);
	MID->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(Tint.R, Tint.G, Tint.B, Opacity));
	MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(Tint.R, Tint.G, Tint.B, Opacity));
	Comp->SetMaterial(0, MID);
	Comp->SetCastShadow(false);
	return true;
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
