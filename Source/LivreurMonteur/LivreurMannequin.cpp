#include "LivreurMannequin.h"
#include "LivreurStatics.h"
#include "LivreurData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"

void FMannequinParts::ForEachMesh(TFunctionRef<void(UStaticMeshComponent*)> Fn) const
{
	UStaticMeshComponent* All[] = { LegL, LegR, ShoeL, ShoeR, Torso, Belt, Logo, ArmL, ArmR, HandL, HandR, Head, EyeL, EyeR, HatMain, HatExtra, Accessory,
		HairMain, HairBack, HairExtra, BrowL, BrowR, Mouth, EyeWhiteL, EyeWhiteR, Nose, EarL, EarR, Neck, Collar, StrapL, StrapR };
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
	P.HairMain = Mesh(TEXT("HairMain"), P.Root, EShape::Sphere, FVector(-1.f, 0.f, MqHeadZ + 7.f), FVector(32.f, 32.f, 20.f));
	P.HairBack = Mesh(TEXT("HairBack"), P.Root, EShape::Cube, FVector(-12.f, 0.f, MqHeadZ - 6.f), FVector(12.f, 30.f, 26.f));
	P.HairExtra = Mesh(TEXT("HairExtra"), P.Root, EShape::Sphere, FVector(-12.f, 0.f, MqHeadZ + 12.f), FVector(16.f, 16.f, 16.f));
	P.BrowL = Mesh(TEXT("BrowL"), P.Root, EShape::Cube, FVector(13.5f, -6.f, MqHeadZ + 8.f), FVector(2.f, 8.f, 2.f));
	P.BrowR = Mesh(TEXT("BrowR"), P.Root, EShape::Cube, FVector(13.5f, 6.f, MqHeadZ + 8.f), FVector(2.f, 8.f, 2.f));
	P.Mouth = Mesh(TEXT("Mouth"), P.Root, EShape::Cube, FVector(14.f, 0.f, MqHeadZ - 7.f), FVector(2.f, 9.f, 2.f));
	P.EyeWhiteL = Mesh(TEXT("EyeWhiteL"), P.Root, EShape::Sphere, FVector(12.f, -6.5f, MqHeadZ + 2.f), FVector(5.f, 9.f, 10.f));
	P.EyeWhiteR = Mesh(TEXT("EyeWhiteR"), P.Root, EShape::Sphere, FVector(12.f, 6.5f, MqHeadZ + 2.f), FVector(5.f, 9.f, 10.f));
	P.Nose = Mesh(TEXT("Nose"), P.Root, EShape::Sphere, FVector(15.f, 0.f, MqHeadZ - 2.f), FVector(6.f, 6.f, 7.f));
	P.EarL = Mesh(TEXT("EarL"), P.Root, EShape::Sphere, FVector(0.f, -15.f, MqHeadZ), FVector(6.f, 5.f, 9.f));
	P.EarR = Mesh(TEXT("EarR"), P.Root, EShape::Sphere, FVector(0.f, 15.f, MqHeadZ), FVector(6.f, 5.f, 9.f));
	P.Neck = Mesh(TEXT("Neck"), P.Root, EShape::Cylindre, FVector(0.f, 0.f, 152.f), FVector(13.f, 13.f, 12.f));
	P.Collar = Mesh(TEXT("Collar"), P.Root, EShape::Cylindre, FVector(0.f, 0.f, 149.f), FVector(22.f, 30.f, 5.f));
	P.StrapL = Mesh(TEXT("StrapL"), P.Root, EShape::Cube, FVector(13.f, -11.f, 122.f), FVector(2.f, 6.f, 52.f));
	P.StrapR = Mesh(TEXT("StrapR"), P.Root, EShape::Cube, FVector(13.f, 11.f, 122.f), FVector(2.f, 6.f, 52.f));

	// Optimisation : les petits détails du visage ne projettent pas d'ombre et ne sont plus dessinés
	// au-delà de 25 m (invisibles à cette distance) — beaucoup moins de pièces à afficher en ville.
	for (UStaticMeshComponent* Detail : { P.EyeL.Get(), P.EyeR.Get(), P.EyeWhiteL.Get(), P.EyeWhiteR.Get(), P.BrowL.Get(), P.BrowR.Get(),
		P.Mouth.Get(), P.Nose.Get(), P.EarL.Get(), P.EarR.Get(), P.Logo.Get(), P.Accessory.Get(), P.StrapL.Get(), P.StrapR.Get(), P.Collar.Get() })
	{
		Detail->SetCastShadow(false);
		Detail->SetCullDistance(2500.f);
	}
	for (UStaticMeshComponent* Small : { P.Neck.Get(), P.HandL.Get(), P.HandR.Get(), P.HatExtra.Get(), P.HairExtra.Get(), P.Belt.Get() })
	{
		Small->SetCullDistance(6000.f);
	}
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
	const bool bFemme = A.Gender == 1;
	float TorsoY = 46.f, TorsoX = 26.f;
	if (A.BodyType == 0) { TorsoY = 38.f; TorsoX = 22.f; }
	else if (A.BodyType == 2) { TorsoY = 56.f; TorsoX = 36.f; }
	if (bFemme)
	{
		// Epaules plus étroites, taille marquée, hanches un peu plus larges
		TorsoY -= 6.f;
		TorsoX -= 2.f;
	}
	// Design arrondi : torse ovale, membres cylindriques (à facettes en style low poly)
	ConfigureShape(P.Torso, EShape::Cylindre, FVector(0.f, 0.f, 120.f), FVector(TorsoX + 4.f, TorsoY, 60.f));
	const float BeltY = bFemme ? TorsoY + 8.f : TorsoY + 2.f;
	ConfigureShape(P.Belt, EShape::Cylindre, FVector(0.f, 0.f, 92.f), FVector(TorsoX + 6.f, BeltY, bFemme ? 10.f : 7.f));
	const float HipY = bFemme ? 13.f : 12.f;
	P.HipL->SetRelativeLocation(FVector(0.f, -HipY, MqHipZ));
	P.HipR->SetRelativeLocation(FVector(0.f, HipY, MqHipZ));
	const FVector LegSize = bFemme ? FVector(16.f, 15.f, 86.f) : FVector(18.f, 17.f, 86.f);
	ConfigureShape(P.LegL, EShape::Cylindre, FVector(0.f, 0.f, -43.f), LegSize + FVector(2.f, 2.f, 0.f));
	ConfigureShape(P.LegR, EShape::Cylindre, FVector(0.f, 0.f, -43.f), LegSize + FVector(2.f, 2.f, 0.f));
	// Chaussures de sécurité arrondies
	ConfigureShape(P.ShoeL, EShape::Sphere, FVector(6.f, 0.f, -84.f), FVector(32.f, 20.f, 13.f));
	ConfigureShape(P.ShoeR, EShape::Sphere, FVector(6.f, 0.f, -84.f), FVector(32.f, 20.f, 13.f));
	const FVector ArmSize = bFemme ? FVector(12.f, 12.f, 56.f) : FVector(14.f, 14.f, 58.f);
	ConfigureShape(P.ArmL, EShape::Cylindre, FVector(0.f, 0.f, -ArmSize.Z * 0.5f), ArmSize);
	ConfigureShape(P.ArmR, EShape::Cylindre, FVector(0.f, 0.f, -ArmSize.Z * 0.5f), ArmSize);
	ConfigureShape(P.Head, EShape::Sphere, FVector(0.f, 0.f, MqHeadZ), bFemme ? FVector(28.f, 28.f, 31.f) : FVector(30.f, 30.f, 32.f));
	ConfigureShape(P.Logo, EShape::Cube, FVector((TorsoX + 4.f) * 0.5f, 0.f, 128.f), FVector(4.f, 12.f, 9.f));
	// Salopette : bretelles de la couleur du pantalon, col blanc, cou
	const float FrontX = (TorsoX + 4.f) * 0.5f - 1.f;
	ConfigureShape(P.StrapL, EShape::Cube, FVector(FrontX, -TorsoY * 0.26f, 121.f), FVector(4.f, 6.f, 56.f));
	ConfigureShape(P.StrapR, EShape::Cube, FVector(FrontX, TorsoY * 0.26f, 121.f), FVector(4.f, 6.f, 56.f));
	ConfigureShape(P.Collar, EShape::Cylindre, FVector(0.f, 0.f, 150.f), FVector(TorsoX * 0.8f, TorsoY * 0.6f, 5.f));
	P.ShoulderL->SetRelativeLocation(FVector(0.f, -(TorsoY * 0.5f + 7.f), MqShoulderZ));
	P.ShoulderR->SetRelativeLocation(FVector(0.f, (TorsoY * 0.5f + 7.f), MqShoulderZ));

	SetColor(P.Torso, A.ShirtColor);
	SetColor(P.ArmL, A.ShirtColor);
	SetColor(P.ArmR, A.ShirtColor);
	SetColor(P.Logo, FLinearColor::White);
	SetColor(P.StrapL, A.PantsColor);
	SetColor(P.StrapR, A.PantsColor);
	SetColor(P.Collar, FMath::Lerp(A.ShirtColor, FLinearColor::White, 0.7f));
	SetColor(P.Neck, A.SkinColor * 0.94f);
	SetColor(P.Nose, A.SkinColor * 0.96f);
	SetColor(P.EarL, A.SkinColor);
	SetColor(P.EarR, A.SkinColor);
	SetColor(P.LegL, A.PantsColor);
	SetColor(P.LegR, A.PantsColor);
	SetColor(P.Belt, Dark);
	SetColor(P.ShoeL, LivreurData::SRGB(60, 45, 35));
	SetColor(P.ShoeR, LivreurData::SRGB(60, 45, 35));
	SetColor(P.Head, A.SkinColor);
	SetColor(P.HandL, A.SkinColor);
	SetColor(P.HandR, A.SkinColor);
	// Visage : grands yeux de dessin animé (blanc + iris), sourcils (couleur des cheveux), bouche
	const float EyeSize = bFemme ? 6.f : 5.5f;
	const FVector WhiteSize = bFemme ? FVector(5.f, 9.f, 11.f) : FVector(5.f, 8.5f, 10.f);
	const float HeadR = bFemme ? 14.f : 15.f;
	ConfigureShape(P.EyeWhiteL, EShape::Sphere, FVector(HeadR - 2.5f, -6.5f, MqHeadZ + 2.f), WhiteSize);
	ConfigureShape(P.EyeWhiteR, EShape::Sphere, FVector(HeadR - 2.5f, 6.5f, MqHeadZ + 2.f), WhiteSize);
	SetColor(P.EyeWhiteL, FLinearColor(0.97f, 0.97f, 0.95f));
	SetColor(P.EyeWhiteR, FLinearColor(0.97f, 0.97f, 0.95f));
	ConfigureShape(P.EyeL, EShape::Sphere, FVector(HeadR - 0.3f, -6.3f, MqHeadZ + 1.5f), FVector(2.5f, EyeSize, EyeSize * 1.1f));
	ConfigureShape(P.EyeR, EShape::Sphere, FVector(HeadR - 0.3f, 6.3f, MqHeadZ + 1.5f), FVector(2.5f, EyeSize, EyeSize * 1.1f));
	ConfigureShape(P.Nose, EShape::Sphere, FVector(HeadR, 0.f, MqHeadZ - 2.5f), FVector(6.f, 6.f, 7.f));
	ConfigureShape(P.EarL, EShape::Sphere, FVector(0.f, -HeadR, MqHeadZ), FVector(6.f, 5.f, 9.f));
	ConfigureShape(P.EarR, EShape::Sphere, FVector(0.f, HeadR, MqHeadZ), FVector(6.f, 5.f, 9.f));
	SetColor(P.EyeL, A.EyeColor);
	SetColor(P.EyeR, A.EyeColor);
	const FVector BrowSize = bFemme ? FVector(2.f, 8.f, 1.2f) : FVector(2.f, 9.f, 2.4f);
	const float BrowZ = MqHeadZ + (bFemme ? 9.f : 8.f);
	ConfigureShape(P.BrowL, EShape::Cube, FVector(13.f, -6.f, BrowZ), BrowSize, FRotator(0.f, 0.f, bFemme ? -8.f : 0.f));
	ConfigureShape(P.BrowR, EShape::Cube, FVector(13.f, 6.f, BrowZ), BrowSize, FRotator(0.f, 0.f, bFemme ? 8.f : 0.f));
	SetColor(P.BrowL, A.HairColor * 0.8f);
	SetColor(P.BrowR, A.HairColor * 0.8f);
	ConfigureShape(P.Mouth, EShape::Sphere, FVector(13.5f, 0.f, MqHeadZ - 8.f), bFemme ? FVector(3.f, 10.f, 4.f) : FVector(3.f, 10.f, 3.f));
	SetColor(P.Mouth, bFemme ? LivreurData::SRGB(190, 60, 80) : LivreurData::SRGB(120, 50, 45));

	// Cheveux
	{
		const float HZ = MqHeadZ;
		bool bMain = true, bBack = false, bExtra = false;
		switch (A.HairStyle)
		{
		case 0: // Rasé
			bMain = false;
			break;
		case 1: // Court
			ConfigureShape(P.HairMain, EShape::Sphere, FVector(-1.5f, 0.f, HZ + 6.f), FVector(32.f, 32.f, 22.f));
			break;
		case 2: // Mi-long
			ConfigureShape(P.HairMain, EShape::Sphere, FVector(-1.5f, 0.f, HZ + 6.f), FVector(33.f, 33.f, 23.f));
			ConfigureShape(P.HairBack, EShape::Cube, FVector(-9.f, 0.f, HZ - 6.f), FVector(16.f, 32.f, 26.f));
			bBack = true;
			break;
		case 3: // Long
			ConfigureShape(P.HairMain, EShape::Sphere, FVector(-1.5f, 0.f, HZ + 6.f), FVector(33.f, 33.f, 23.f));
			ConfigureShape(P.HairBack, EShape::Cube, FVector(-10.f, 0.f, HZ - 18.f), FVector(14.f, 34.f, 52.f));
			bBack = true;
			break;
		case 4: // Queue de cheval
			ConfigureShape(P.HairMain, EShape::Sphere, FVector(-1.5f, 0.f, HZ + 6.f), FVector(32.f, 32.f, 22.f));
			ConfigureShape(P.HairExtra, EShape::Cone, FVector(-21.f, 0.f, HZ - 6.f), FVector(13.f, 13.f, 36.f), FRotator(0.f, 0.f, 180.f));
			ConfigureShape(P.HairBack, EShape::Sphere, FVector(-16.f, 0.f, HZ + 8.f), FVector(10.f, 10.f, 10.f));
			bBack = bExtra = true;
			break;
		case 5: // Chignon
			ConfigureShape(P.HairMain, EShape::Sphere, FVector(-1.5f, 0.f, HZ + 6.f), FVector(32.f, 32.f, 22.f));
			ConfigureShape(P.HairExtra, EShape::Sphere, FVector(-11.f, 0.f, HZ + 16.f), FVector(17.f, 17.f, 15.f));
			bExtra = true;
			break;
		case 6: // Bouclé
			ConfigureShape(P.HairMain, EShape::Sphere, FVector(-3.f, 0.f, HZ + 8.f), FVector(40.f, 40.f, 34.f));
			break;
		case 7: // Crête
			ConfigureShape(P.HairMain, EShape::Cube, FVector(-2.f, 0.f, HZ + 17.f), FVector(30.f, 5.f, 14.f));
			break;
		default:
			bMain = false;
			break;
		}
		// Sous un couvre-chef, seuls les cheveux qui dépassent derrière restent visibles
		const bool bHat = A.HatType != 0;
		P.HairMain->SetVisibility(bMain && !(bHat && A.HairStyle != 6));
		P.HairBack->SetVisibility(bBack);
		P.HairExtra->SetVisibility(bExtra && !(bHat && A.HairStyle == 5));
		SetColor(P.HairMain, A.HairColor);
		SetColor(P.HairBack, A.HairColor);
		SetColor(P.HairExtra, A.HairColor);
	}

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
		ConfigureShape(P.Accessory, EShape::Cube, FVector(16.f, 0.f, H + 2.f), FVector(3.f, 28.f, 8.f));
		SetColor(P.Accessory, Dark);
		break;
	case 2: // Moustache
		ConfigureShape(P.Accessory, EShape::Cube, FVector(15.5f, 0.f, H - 6.5f), FVector(3.f, 16.f, 3.5f));
		SetColor(P.Accessory, A.HairStyle == 0 ? Brown : A.HairColor);
		break;
	case 3: // Barbe
		ConfigureShape(P.Accessory, EShape::Sphere, FVector(7.f, 0.f, H - 10.f), FVector(22.f, 27.f, 18.f));
		SetColor(P.Accessory, A.HairStyle == 0 ? Brown : A.HairColor);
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
	// Le personnage se tient sur un petit podium
	Parts.Root->SetRelativeLocation(FVector(0.f, 0.f, 12.f));
	Podium = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Podium"));
	Podium->SetupAttachment(SceneRoot);
	LivreurStatics::ConfigureShape(Podium, EShape::Cylindre, FVector(0.f, 0.f, 6.f), FVector(120.f, 120.f, 12.f));
	LivreurStatics::DisableCollision(Podium);
	PodiumRim = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PodiumRim"));
	PodiumRim->SetupAttachment(SceneRoot);
	LivreurStatics::ConfigureShape(PodiumRim, EShape::Cylindre, FVector(0.f, 0.f, 3.f), FVector(132.f, 132.f, 6.f));
	LivreurStatics::DisableCollision(PodiumRim);
}

void AMannequinActor::BeginPlay()
{
	Super::BeginPlay();
	LivreurStatics::SetColor(Podium, LivreurData::SRGB(235, 232, 225));
	LivreurStatics::SetColor(PodiumRim, LivreurData::SRGB(245, 125, 25));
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
