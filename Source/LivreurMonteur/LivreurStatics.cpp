#include "LivreurStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"

namespace
{
	// ---- Formes low poly ----

	void LpTri(TArray<FVector3f>& T, const FVector3f& A, const FVector3f& B, const FVector3f& C)
	{
		T.Add(A);
		T.Add(B);
		T.Add(C);
	}

	TArray<FVector3f> LpCylinder(int32 Sides)
	{
		TArray<FVector3f> T;
		const float R = 50.f, H = 50.f;
		for (int32 i = 0; i < Sides; ++i)
		{
			const float A0 = 2.f * PI * i / Sides;
			const float A1 = 2.f * PI * (i + 1) / Sides;
			const FVector3f P0(FMath::Cos(A0) * R, FMath::Sin(A0) * R, 0.f);
			const FVector3f P1(FMath::Cos(A1) * R, FMath::Sin(A1) * R, 0.f);
			const FVector3f Up(0.f, 0.f, H), Down(0.f, 0.f, -H);
			LpTri(T, P0 + Down, P1 + Down, P1 + Up);
			LpTri(T, P0 + Down, P1 + Up, P0 + Up);
			LpTri(T, Up, P0 + Up, P1 + Up);
			LpTri(T, Down, P1 + Down, P0 + Down);
		}
		return T;
	}

	TArray<FVector3f> LpCone(int32 Sides)
	{
		TArray<FVector3f> T;
		const float R = 50.f, H = 50.f;
		const FVector3f Apex(0.f, 0.f, H), Base(0.f, 0.f, -H);
		for (int32 i = 0; i < Sides; ++i)
		{
			const float A0 = 2.f * PI * i / Sides;
			const float A1 = 2.f * PI * (i + 1) / Sides;
			const FVector3f P0(FMath::Cos(A0) * R, FMath::Sin(A0) * R, -H);
			const FVector3f P1(FMath::Cos(A1) * R, FMath::Sin(A1) * R, -H);
			LpTri(T, P0, P1, Apex);
			LpTri(T, Base, P1, P0);
		}
		return T;
	}

	/** Icosaèdre subdivisé une fois (80 facettes), rayon 50. */
	TArray<FVector3f> LpSphere()
	{
		const float Phi = (1.f + FMath::Sqrt(5.f)) * 0.5f;
		TArray<FVector3f> V = {
			FVector3f(-1, Phi, 0), FVector3f(1, Phi, 0), FVector3f(-1, -Phi, 0), FVector3f(1, -Phi, 0),
			FVector3f(0, -1, Phi), FVector3f(0, 1, Phi), FVector3f(0, -1, -Phi), FVector3f(0, 1, -Phi),
			FVector3f(Phi, 0, -1), FVector3f(Phi, 0, 1), FVector3f(-Phi, 0, -1), FVector3f(-Phi, 0, 1)
		};
		static const int32 F[20][3] = {
			{0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},
			{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}
		};
		auto OnSphere = [](const FVector3f& P) { return P.GetSafeNormal() * 50.f; };
		TArray<FVector3f> T;
		for (const auto& Face : F)
		{
			const FVector3f A = OnSphere(V[Face[0]]), B = OnSphere(V[Face[1]]), C = OnSphere(V[Face[2]]);
			const FVector3f AB = OnSphere((A + B) * 0.5f), BC = OnSphere((B + C) * 0.5f), CA = OnSphere((C + A) * 0.5f);
			LpTri(T, A, AB, CA);
			LpTri(T, B, BC, AB);
			LpTri(T, C, CA, BC);
			LpTri(T, AB, BC, CA);
		}
		return T;
	}

	/**
	 * Construit un UStaticMesh à facettes : chaque triangle a ses propres sommets et sa normale (ombrage plat).
	 * Chaque triangle est émis dans les deux sens d'enroulement avec la normale vers l'extérieur :
	 * la face visible de l'extérieur est toujours correctement éclairée, quel que soit le sens attendu par le moteur.
	 */
	UStaticMesh* LpBuildMesh(const TCHAR* Name, const TArray<FVector3f>& Tris)
	{
		FMeshDescription Desc;
		FStaticMeshAttributes Attributes(Desc);
		Attributes.Register();
		TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
		TVertexInstanceAttributesRef<float> Signs = Attributes.GetVertexInstanceBinormalSigns();
		TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();
		UVs.SetNumChannels(1);

		const FPolygonGroupID Group = Desc.CreatePolygonGroup();
		Attributes.GetPolygonGroupMaterialSlotNames()[Group] = FName(TEXT("Base"));

		for (int32 t = 0; t + 2 < Tris.Num(); t += 3)
		{
			const FVector3f P[3] = { Tris[t], Tris[t + 1], Tris[t + 2] };
			FVector3f N = FVector3f::CrossProduct(P[1] - P[0], P[2] - P[0]).GetSafeNormal();
			const FVector3f Centroid = (P[0] + P[1] + P[2]) / 3.f;
			if (FVector3f::DotProduct(N, Centroid) < 0.f) { N = -N; } // formes convexes centrées : normale vers l'extérieur
			FVector3f Tan = FVector3f::CrossProduct(N, FVector3f(0.f, 0.f, 1.f));
			if (Tan.SizeSquared() < 1e-4f) { Tan = FVector3f(1.f, 0.f, 0.f); }
			Tan.Normalize();

			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				TArray<FVertexInstanceID> Ids;
				Ids.SetNum(3);
				for (int32 k = 0; k < 3; ++k)
				{
					const int32 Src = Pass == 0 ? k : (k == 0 ? 0 : 3 - k);
					const FVertexID V = Desc.CreateVertex();
					Positions[V] = P[Src];
					const FVertexInstanceID I = Desc.CreateVertexInstance(V);
					Normals[I] = N;
					Tangents[I] = Tan;
					Signs[I] = 1.f;
					UVs.Set(I, 0, FVector2f(P[Src].X / 100.f + 0.5f, P[Src].Z / 100.f + 0.5f));
					Ids[k] = I;
				}
				Desc.CreateTriangle(Group, Ids);
			}
		}

		UStaticMesh* Mesh = NewObject<UStaticMesh>(GetTransientPackage(), FName(Name), RF_Transient);
		// Constructeur à 2 arguments : le 3e (nom importé) n'existe que dans l'éditeur, pas dans le jeu empaqueté.
		Mesh->GetStaticMaterials().Add(FStaticMaterial(LivreurStatics::GetBaseMaterial(), FName(TEXT("Base"))));
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bBuildSimpleCollision = true;
		Params.bFastBuild = true;
		Params.bCommitMeshDescription = false;
		Params.bMarkPackageDirty = false;
		TArray<const FMeshDescription*> Descs;
		Descs.Add(&Desc);
		if (!Mesh->BuildFromMeshDescriptions(Descs, Params))
		{
			return nullptr;
		}
		Mesh->AddToRoot();
		return Mesh;
	}
}

UStaticMesh* LivreurStatics::GetLowPolyMesh(EShape Shape)
{
	static UStaticMesh* Cache[4] = { nullptr, nullptr, nullptr, nullptr };
	static bool bTried[4] = { false, false, false, false };
	const int32 I = FMath::Clamp((int32)Shape, 0, 3);
	if (Shape == EShape::Cube)
	{
		return GetShapeMesh(EShape::Cube);
	}
	if (!bTried[I])
	{
		bTried[I] = true;
		switch (Shape)
		{
		case EShape::Cylindre: Cache[I] = LpBuildMesh(TEXT("LowPolyCylinder"), LpCylinder(8)); break;
		case EShape::Cone:     Cache[I] = LpBuildMesh(TEXT("LowPolyCone"), LpCone(7)); break;
		case EShape::Sphere:   Cache[I] = LpBuildMesh(TEXT("LowPolySphere"), LpSphere()); break;
		default: break;
		}
	}
	return Cache[I] ? Cache[I] : GetShapeMesh(Shape);
}

void LivreurStatics::ApplyLowPoly(UStaticMeshComponent* Comp)
{
	if (!Comp || Comp->IsTemplate() || Comp->Mobility == EComponentMobility::Static)
	{
		return;
	}
	const UWorld* World = Comp->GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}
	const UStaticMesh* Current = Comp->GetStaticMesh();
	if (!Current)
	{
		return;
	}
	for (EShape Shape : { EShape::Sphere, EShape::Cylindre, EShape::Cone })
	{
		if (Current == GetShapeMesh(Shape))
		{
			UStaticMesh* Low = GetLowPolyMesh(Shape);
			if (Low && Low != Current)
			{
				Comp->SetStaticMesh(Low);
			}
			return;
		}
	}
}

FLinearColor LivreurStatics::Stylize(const FLinearColor& Color)
{
	// Couleurs franches façon low poly : saturation un peu renforcée, gris laissés neutres.
	FLinearColor HSV = Color.LinearRGBToHSV();
	if (HSV.G > 0.12f)
	{
		HSV.G = FMath::Min(1.f, HSV.G * 1.15f);
	}
	HSV.B = FMath::Min(1.f, HSV.B * 1.06f + 0.01f);
	FLinearColor Out = HSV.HSVToLinearRGB();
	Out.A = Color.A;
	return Out;
}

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
	// Style low poly : les formes rondes passent en version à facettes
	ApplyLowPoly(Cast<UStaticMeshComponent>(Comp));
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
	MID->SetVectorParameterValue(TEXT("Color"), Stylize(Color));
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
