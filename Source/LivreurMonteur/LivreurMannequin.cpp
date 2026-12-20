#include "LivreurMannequin.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"

void FMannequinParts::ForEachMesh(TFunctionRef<void(UStaticMeshComponent*)> Fn) const
{
	UStaticMeshComponent* All[] = { LegL, LegR, ShoeL, ShoeR, Torso, Belt, Logo, ArmL, ArmR, HandL, HandR, Head, EyeL, EyeR, HatMain, HatExtra, Accessory };
	for (UStaticMeshComponent* C : All)
	{
		if (C)
		{
			Fn(C);
		}
	}
}

namespace
{
	const float MqHeadZ = 167.f;
	const float MqShoulderZ = 145.f;
	const float MqHipZ = 90.f;
}

void LivreurMannequin::Create(AActor* Owner, USceneComponent* Parent, FMannequinParts& P, const TCHAR* Prefix)
{
	auto MakeName = [Prefix](const TCHAR* Suffix)
	{
		return FName(*FString::Printf(TEXT("%s_%s"), Prefix, Suffix));
	};
	auto Scene = [&](const TCHAR* Suffix, USceneComponent* Attach, const FVector& Loc)
	{
		USceneComponent* C = Owner->CreateDefaultSubobject<USceneComponent>(MakeName(Suffix));
		C->SetupAttachment(Attach);
		C->SetRelativeLocation(Loc);
		return C;
	};
	auto Mesh = [&](const TCHAR* Suffix, USceneComponent* Attach, EShape Shape, const FVector& Center, const FVector& Size)
	{
		UStaticMeshComponent* C = Owner->CreateDefaultSubobject<UStaticMeshComponent>(MakeName(Suffix));
		C->SetupAttachment(Attach);
		LivreurStatics::ConfigureShape(C, Shape, Center, Size);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		return C;
	};

	P.Root = Scene(TEXT("Root"), Parent, FVector::ZeroVector);

	P.HipL = Scene(TEXT("HipL"), P.Root, FVector(0.f, -12.f, MqHipZ));
	P.HipR = Scene(TEXT("HipR"), P.Root, FVector(0.f, 12.f, MqHipZ));
	P.LegL = Mesh(TEXT("LegL"), P.HipL, EShape::Cube, FVector(0.f, 0.f, -43.f), FVector(18.f, 17.f, 86.f));
	P.LegR = Mesh(TEXT("LegR"), P.HipR, EShape::Cube, FVector(0.f, 0.f, -43.f), FVector(18.f, 17.f, 86.f));
	P.ShoeL = Mesh(TEXT("ShoeL"), P.HipL, EShape::Cube, FVector(5.f, 0.f, -86.f), FVector(28.f, 19.f, 8.f));
	P.ShoeR = Mesh(TEXT("ShoeR"), P.HipR, EShape::Cube, FVector(5.f, 0.f, -86.f), FVector(28.f, 19.f, 8.f));

	P.Torso = Mesh(TEXT("Torso"), P.Root, EShape::Cube, FVector(0.f, 0.f, 120.f), FVector(26.f, 46.f, 60.f));
	P.Belt = Mesh(TEXT("Belt"), P.Root, EShape::Cube, FVector(0.f, 0.f, 92.f), FVector(28.f, 48.f, 6.f));
	P.Logo = Mesh(TEXT("Logo"), P.Root, EShape::Cube, FVector(13.5f, 10.f, 132.f), FVector(1.f, 12.f, 8.f));

	P.ShoulderL = Scene(TEXT("ShoulderL"), P.Root, FVector(0.f, -30.f, MqShoulderZ));
	P.ShoulderR = Scene(TEXT("ShoulderR"), P.Root, FVector(0.f, 30.f, MqShoulderZ));
	P.ArmL = Mesh(TEXT("ArmL"), P.ShoulderL, EShape::Cube, FVector(0.f, 0.f, -29.f), FVector(13.f, 13.f, 58.f));
	P.ArmR = Mesh(TEXT("ArmR"), P.ShoulderR, EShape::Cube, FVector(0.f, 0.f, -29.f), FVector(13.f, 13.f, 58.f));
	P.HandL = Mesh(TEXT("HandL"), P.ShoulderL, EShape::Sphere, FVector(0.f, 0.f, -62.f), FVector(13.f, 13.f, 13.f));
	P.HandR = Mesh(TEXT("HandR"), P.ShoulderR, EShape::Sphere, FVector(0.f, 0.f, -62.f), FVector(13.f, 13.f, 13.f));

	P.Head = Mesh(TEXT("Head"), P.Root, EShape::Sphere, FVector(0.f, 0.f, MqHeadZ), FVector(30.f, 30.f, 32.f));
	P.EyeL = Mesh(TEXT("EyeL"), P.Root, EShape::Sphere, FVector(13.f, -6.f, MqHeadZ + 3.f), FVector(5.f, 5.f, 5.f));
	P.EyeR = Mesh(TEXT("EyeR"), P.Root, EShape::Sphere, FVector(13.f, 6.f, MqHeadZ + 3.f), FVector(5.f, 5.f, 5.f));
	P.HatMain = Mesh(TEXT("HatMain"), P.Root, EShape::Cylindre, FVector(0.f, 0.f, MqHeadZ + 18.f), FVector(32.f, 32.f, 10.f));
	P.HatExtra = Mesh(TEXT("HatExtra"), P.Root, EShape::Cube, FVector(18.f, 0.f, MqHeadZ + 14.f), FVector(18.f, 22.f, 2.f));
	P.Accessory = Mesh(TEXT("Accessory"), P.Root, EShape::Cube, FVector(15.f, 0.f, MqHeadZ + 4.f), FVector(3.f, 26.f, 6.f));
}

void LivreurMannequin::Apply(FMannequinParts& P, const FLivreurAppearance& A)
{
	if (!P.Root)
	{
		return;
	}
	using namespace LivreurStatics;
	const FLinearColor Dark = LivreurData::SRGB(25, 25, 28);
	const FLinearColor Brown = LivreurData::SRGB(80, 50, 30);

	// Silhouette
	float TorsoY = 46.f, TorsoX = 26.f;
	if (A.BodyType == 0) { TorsoY = 38.f; TorsoX = 22.f; }
	else if (A.BodyType == 2) { TorsoY = 56.f; TorsoX = 36.f; }
	ConfigureShape(P.Torso, EShape::Cube, FVector(0.f, 0.f, 120.f), FVector(TorsoX, TorsoY, 60.f));
	ConfigureShape(P.Belt, EShape::Cube, FVector(0.f, 0.f, 92.f), FVector(TorsoX + 2.f, TorsoY + 2.f, 6.f));
	ConfigureShape(P.Logo, EShape::Cube, FVector(TorsoX * 0.5f + 0.5f, TorsoY * 0.2f, 132.f), FVector(1.f, 12.f, 8.f));
	P.ShoulderL->SetRelativeLocation(FVector(0.f, -(TorsoY * 0.5f + 7.f), MqShoulderZ));
	P.ShoulderR->SetRelativeLocation(FVector(0.f, (TorsoY * 0.5f + 7.f), MqShoulderZ));

	SetColor(P.Torso, A.ShirtColor);
	SetColor(P.ArmL, A.ShirtColor);
	SetColor(P.ArmR, A.ShirtColor);
	SetColor(P.Logo, FLinearColor::White);
	SetColor(P.LegL, A.PantsColor);
	SetColor(P.LegR, A.PantsColor);
	SetColor(P.Belt, Dark);
	SetColor(P.ShoeL, Dark);
	SetColor(P.ShoeR, Dark);
	SetColor(P.Head, A.SkinColor);
	SetColor(P.HandL, A.SkinColor);
	SetColor(P.HandR, A.SkinColor);
	SetColor(P.EyeL, Dark);
	SetColor(P.EyeR, Dark);

	// Chapeau
	const float H = MqHeadZ;
	bool bMain = true, bExtra = true;
	switch (A.HatType)
	{
	case 1: // Casquette
		ConfigureShape(P.HatMain, EShape::Cylindre, FVector(0.f, 0.f, H + 15.f), FVector(32.f, 32.f, 9.f));
		ConfigureShape(P.HatExtra, EShape::Cube, FVector(19.f, 0.f, H + 11.f), FVector(16.f, 24.f, 2.f));
		break;
	case 2: // Casque de chantier
		ConfigureShape(P.HatMain, EShape::Sphere, FVector(0.f, 0.f, H + 10.f), FVector(35.f, 35.f, 26.f));
		ConfigureShape(P.HatExtra, EShape::Cylindre, FVector(2.f, 0.f, H + 6.f), FVector(42.f, 40.f, 2.f));
		break;
	case 3: // Bonnet
		ConfigureShape(P.HatMain, EShape::Sphere, FVector(0.f, 0.f, H + 9.f), FVector(33.f, 33.f, 26.f));
		ConfigureShape(P.HatExtra, EShape::Sphere, FVector(0.f, 0.f, H + 24.f), FVector(10.f, 10.f, 10.f));
		break;
	case 4: // Haut-de-forme
		ConfigureShape(P.HatMain, EShape::Cylindre, FVector(0.f, 0.f, H + 30.f), FVector(26.f, 26.f, 34.f));
		ConfigureShape(P.HatExtra, EShape::Cylindre, FVector(0.f, 0.f, H + 13.f), FVector(42.f, 42.f, 2.f));
		break;
	case 5: // Bob
		ConfigureShape(P.HatMain, EShape::Cylindre, FVector(0.f, 0.f, H + 15.f), FVector(30.f, 30.f, 12.f));
		ConfigureShape(P.HatExtra, EShape::Cone, FVector(0.f, 0.f, H + 10.f), FVector(46.f, 46.f, 6.f));
		break;
	default:
		bMain = bExtra = false;
		break;
	}
	P.HatMain->SetVisibility(bMain);
	P.HatExtra->SetVisibility(bExtra);
	SetColor(P.HatMain, A.HatColor);
	SetColor(P.HatExtra, A.HatType == 3 ? FLinearColor::White : A.HatColor);

	// Accessoire
	bool bAcc = true;
	switch (A.FaceAccessory)
	{
	case 1: // Lunettes
		ConfigureShape(P.Accessory, EShape::Cube, FVector(14.5f, 0.f, H + 3.f), FVector(3.f, 26.f, 7.f));
		SetColor(P.Accessory, Dark);
		break;
	case 2: // Moustache
		ConfigureShape(P.Accessory, EShape::Cube, FVector(14.5f, 0.f, H - 6.f), FVector(3.f, 16.f, 4.f));
		SetColor(P.Accessory, Brown);
		break;
	case 3: // Barbe
		ConfigureShape(P.Accessory, EShape::Sphere, FVector(7.f, 0.f, H - 10.f), FVector(22.f, 27.f, 18.f));
		SetColor(P.Accessory, Brown);
		break;
	case 4: // Nez de clown
		ConfigureShape(P.Accessory, EShape::Sphere, FVector(16.f, 0.f, H - 1.f), FVector(8.f, 8.f, 8.f));
		SetColor(P.Accessory, LivreurData::SRGB(230, 20, 20));
		break;
	default:
		bAcc = false;
		break;
	}
	P.Accessory->SetVisibility(bAcc);
}

void LivreurMannequin::Animate(FMannequinParts& P, float WalkPhase, float WalkAmount, bool bCarrying, bool bSitting)
{
	if (!P.Root || !P.HipL)
	{
		return;
	}
	const float Swing = FMath::Sin(WalkPhase) * 35.f * WalkAmount;
	if (bSitting)
	{
		P.HipL->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		P.HipR->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		P.ShoulderL->SetRelativeRotation(FRotator(55.f, 0.f, 0.f));
		P.ShoulderR->SetRelativeRotation(FRotator(55.f, 0.f, 0.f));
		return;
	}
	P.HipL->SetRelativeRotation(FRotator(Swing, 0.f, 0.f));
	P.HipR->SetRelativeRotation(FRotator(-Swing, 0.f, 0.f));
	if (bCarrying)
	{
		P.ShoulderL->SetRelativeRotation(FRotator(80.f, 0.f, 0.f));
		P.ShoulderR->SetRelativeRotation(FRotator(80.f, 0.f, 0.f));
	}
	else
	{
		P.ShoulderL->SetRelativeRotation(FRotator(-Swing * 0.8f, 0.f, 0.f));
		P.ShoulderR->SetRelativeRotation(FRotator(Swing * 0.8f, 0.f, 0.f));
	}
}

void LivreurMannequin::SetOwnerNoSee(FMannequinParts& P, bool bNoSee)
{
	P.ForEachMesh([bNoSee](UStaticMeshComponent* C)
	{
		C->SetOwnerNoSee(bNoSee);
	});
}

void LivreurMannequin::EnableInteractionCollision(FMannequinParts& P, FName Tag)
{
	P.ForEachMesh([Tag](UStaticMeshComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		C->ComponentTags.AddUnique(Tag);
	});
}

// ---------------------------------------------------------------------------

AMannequinActor::AMannequinActor()
{
	PrimaryActorTick.bCanEverTick = true;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	LivreurMannequin::Create(this, SceneRoot, Parts, TEXT("Apercu"));
}

void AMannequinActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (bSpin && Parts.Root)
	{
		Parts.Root->SetRelativeRotation(FRotator(0.f, FMath::Sin(Time * 0.6f) * 35.f, 0.f));
	}
	LivreurMannequin::Animate(Parts, Time * 2.f, 0.08f, false, false);
}

void AMannequinActor::SetAppearance(const FLivreurAppearance& Appearance)
{
	LivreurMannequin::Apply(Parts, Appearance);
}
