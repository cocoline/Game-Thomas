#include "LivreurData.h"

FLinearColor LivreurData::SRGB(uint8 R, uint8 G, uint8 B)
{
	return FLinearColor::FromSRGBColor(FColor(R, G, B));
}

namespace
{
	using LivreurData::SRGB;

	FFurniturePartDef MakePartDef(const TCHAR* Name, EShape Shape, const FVector& Center, const FVector& Size, const FLinearColor& Color, ELivreurTool Tool)
	{
		FFurniturePartDef D;
		D.Name = Name;
		D.Shape = Shape;
		D.Center = Center;
		D.Size = Size;
		D.Color = Color;
		D.Tool = Tool;
		return D;
	}

	void ComputeBounds(FFurnitureDef& Def)
	{
		FBox Box(ForceInit);
		for (const FFurniturePartDef& Part : Def.Parts)
		{
			Box += Part.Center - Part.Size * 0.5f;
			Box += Part.Center + Part.Size * 0.5f;
		}
		const float HX = FMath::Max(FMath::Abs(Box.Min.X), FMath::Abs(Box.Max.X));
		const float HY = FMath::Max(FMath::Abs(Box.Min.Y), FMath::Abs(Box.Max.Y));
		Def.HalfExtent = FVector(HX, HY, Box.Max.Z * 0.5f);
	}

	TArray<FFurnitureDef> BuildFurniture()
	{
		const FLinearColor BoisClair = SRGB(196, 154, 108);
		const FLinearColor BoisFonce = SRGB(110, 72, 45);
		const FLinearColor Blanc = SRGB(235, 235, 228);
		const FLinearColor Noir = SRGB(30, 30, 32);
		const FLinearColor Metal = SRGB(150, 152, 158);
		const FLinearColor TissuBleu = SRGB(52, 84, 140);
		const FLinearColor TissuGris = SRGB(110, 112, 118);
		const FLinearColor Matelas = SRGB(240, 240, 250);

		using T = ELivreurTool;
		using S = EShape;
		TArray<FFurnitureDef> List;

		{
			FFurnitureDef D; D.Id = TEXT("chaise"); D.Name = TEXT("Chaise ASSIZ"); D.CartonSize = ECartonSize::Petit; D.Price = 45; D.SpeedFactor = 0.95f;
			D.Parts.Add(MakePartDef(TEXT("l'assise"), S::Cube, FVector(0, 0, 45), FVector(45, 45, 5), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le pied avant gauche"), S::Cube, FVector(18, -18, 21), FVector(4, 4, 42), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied avant droit"), S::Cube, FVector(18, 18, 21), FVector(4, 4, 42), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied arrière gauche"), S::Cube, FVector(-18, -18, 21), FVector(4, 4, 42), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied arrière droit"), S::Cube, FVector(-18, 18, 21), FVector(4, 4, 42), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le dossier"), S::Cube, FVector(-20, 0, 72), FVector(4, 45, 50), BoisClair, T::Tournevis));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("table"); D.Name = TEXT("Table TABLO RASA"); D.CartonSize = ECartonSize::Grand; D.Price = 120; D.SpeedFactor = 0.75f; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le plateau"), S::Cube, FVector(0, 0, 74), FVector(140, 80, 4), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le pied 1"), S::Cube, FVector(62, 32, 36), FVector(6, 6, 72), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied 2"), S::Cube, FVector(62, -32, 36), FVector(6, 6, 72), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied 3"), S::Cube, FVector(-62, 32, 36), FVector(6, 6, 72), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied 4"), S::Cube, FVector(-62, -32, 36), FVector(6, 6, 72), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("la traverse"), S::Cube, FVector(0, 0, 20), FVector(118, 4, 4), BoisFonce, T::Marteau));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("biblio"); D.Name = TEXT("Bibliothèque LIVR'ÉTAGÈRE"); D.CartonSize = ECartonSize::Grand; D.NumCartons = 2; D.Price = 160; D.SpeedFactor = 0.65f; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le montant gauche"), S::Cube, FVector(0, -40, 100), FVector(30, 2, 200), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le montant droit"), S::Cube, FVector(0, 40, 100), FVector(30, 2, 200), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("l'étagère du bas"), S::Cube, FVector(0, 0, 5), FVector(30, 78, 2), BoisClair, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("l'étagère 2"), S::Cube, FVector(0, 0, 50), FVector(30, 78, 2), BoisClair, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("l'étagère 3"), S::Cube, FVector(0, 0, 100), FVector(30, 78, 2), BoisClair, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("l'étagère 4"), S::Cube, FVector(0, 0, 150), FVector(30, 78, 2), BoisClair, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("le chapeau"), S::Cube, FVector(0, 0, 199), FVector(30, 82, 2), BoisClair, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le panneau arrière"), S::Cube, FVector(-14.5f, 0, 100), FVector(1, 80, 200), Blanc, T::Marteau));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("bureau"); D.Name = TEXT("Bureau BURÔ KRATT"); D.CartonSize = ECartonSize::Grand; D.Price = 140; D.SpeedFactor = 0.7f; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le flanc gauche"), S::Cube, FVector(0, -58, 36), FVector(58, 3, 72), Blanc, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le flanc droit"), S::Cube, FVector(0, 58, 36), FVector(58, 3, 72), Blanc, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le panneau de fond"), S::Cube, FVector(-26, 0, 50), FVector(3, 113, 40), Blanc, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le plateau"), S::Cube, FVector(0, 0, 74), FVector(62, 122, 3), BoisClair, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le tiroir"), S::Cube, FVector(5, 30, 62), FVector(50, 50, 14), Blanc, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("la poignée du tiroir"), S::Cube, FVector(31, 30, 62), FVector(2, 14, 2), Metal, T::Tournevis));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("lit"); D.Name = TEXT("Lit DODO EXPRESS"); D.CartonSize = ECartonSize::Grand; D.NumCartons = 2; D.Price = 260; D.SpeedFactor = 0.55f;
			D.Parts.Add(MakePartDef(TEXT("le côté gauche du cadre"), S::Cube, FVector(0, -80, 20), FVector(200, 5, 25), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le côté droit du cadre"), S::Cube, FVector(0, 80, 20), FVector(200, 5, 25), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied de lit"), S::Cube, FVector(98, 0, 20), FVector(5, 160, 25), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("la tête de lit"), S::Cube, FVector(-100, 0, 50), FVector(6, 170, 90), BoisFonce, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le sommier à lattes"), S::Cube, FVector(0, 0, 27), FVector(192, 155, 3), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le matelas"), S::Cube, FVector(0, 0, 39), FVector(192, 155, 20), Matelas, T::Mains));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("armoire"); D.Name = TEXT("Armoire PENDERIE LAURETTE"); D.CartonSize = ECartonSize::Grand; D.NumCartons = 3; D.Price = 320; D.SpeedFactor = 0.5f; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le côté gauche"), S::Cube, FVector(0, -50, 100), FVector(60, 2, 200), Blanc, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le côté droit"), S::Cube, FVector(0, 50, 100), FVector(60, 2, 200), Blanc, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le fond du caisson"), S::Cube, FVector(0, 0, 2), FVector(60, 98, 4), Blanc, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le dessus du caisson"), S::Cube, FVector(0, 0, 199), FVector(60, 102, 2), Blanc, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le panneau arrière"), S::Cube, FVector(-29.5f, 0, 100), FVector(1, 100, 200), Blanc, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("la tringle"), S::Cylindre, FVector(0, 0, 175), FVector(3, 3, 96), Metal, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("la porte gauche"), S::Cube, FVector(31, -25, 101), FVector(2, 49, 196), BoisClair, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("la porte droite"), S::Cube, FVector(31, 25, 101), FVector(2, 49, 196), BoisClair, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("les poignées"), S::Cube, FVector(33, 0, 105), FVector(3, 14, 18), Metal, T::Tournevis));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("canape"); D.Name = TEXT("Canapé MOELLEUX-TOI"); D.CartonSize = ECartonSize::Grand; D.NumCartons = 2; D.Price = 280; D.SpeedFactor = 0.55f; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le pied 1"), S::Cube, FVector(35, -90, 4), FVector(6, 6, 8), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le pied 2"), S::Cube, FVector(35, 90, 4), FVector(6, 6, 8), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le pied 3"), S::Cube, FVector(-35, -90, 4), FVector(6, 6, 8), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le pied 4"), S::Cube, FVector(-35, 90, 4), FVector(6, 6, 8), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le socle"), S::Cube, FVector(0, 0, 23), FVector(90, 200, 30), TissuBleu, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le dossier"), S::Cube, FVector(-37, 0, 65), FVector(16, 200, 55), TissuBleu, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("l'accoudoir gauche"), S::Cube, FVector(0, -95, 48), FVector(90, 10, 40), TissuBleu, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("l'accoudoir droit"), S::Cube, FVector(0, 95, 48), FVector(90, 10, 40), TissuBleu, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("les coussins"), S::Cube, FVector(6, 0, 45), FVector(78, 178, 14), TissuGris, T::Mains));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("tablebasse"); D.Name = TEXT("Table basse BASSE BESOIN"); D.CartonSize = ECartonSize::Moyen; D.Price = 70; D.SpeedFactor = 0.85f; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le plateau"), S::Cube, FVector(0, 0, 42), FVector(100, 55, 4), BoisFonce, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le pied 1"), S::Cube, FVector(45, 22, 20), FVector(5, 5, 40), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le pied 2"), S::Cube, FVector(45, -22, 20), FVector(5, 5, 40), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le pied 3"), S::Cube, FVector(-45, 22, 20), FVector(5, 5, 40), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le pied 4"), S::Cube, FVector(-45, -22, 20), FVector(5, 5, 40), Noir, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("la tablette inférieure"), S::Cube, FVector(0, 0, 12), FVector(88, 42, 2), BoisFonce, T::Marteau));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("lampadaire"); D.Name = TEXT("Lampadaire LUMI ÈRE"); D.CartonSize = ECartonSize::Petit; D.Price = 50; D.SpeedFactor = 0.95f; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le socle"), S::Cylindre, FVector(0, 0, 2), FVector(32, 32, 4), Noir, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le mât"), S::Cylindre, FVector(0, 0, 84), FVector(3, 3, 160), Metal, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("l'ampoule"), S::Sphere, FVector(0, 0, 165), FVector(10, 10, 10), SRGB(255, 244, 200), T::Mains));
			D.Parts.Add(MakePartDef(TEXT("l'abat-jour"), S::Cone, FVector(0, 0, 172), FVector(40, 40, 28), SRGB(240, 225, 190), T::Mains));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("fauteuilbureau"); D.Name = TEXT("Fauteuil PIVOTTE"); D.CartonSize = ECartonSize::Moyen; D.Price = 110; D.SpeedFactor = 0.85f; D.bHome = false; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("la première branche du piètement"), S::Cube, FVector(0, 0, 5), FVector(60, 6, 4), Noir, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("la seconde branche du piètement"), S::Cube, FVector(0, 0, 5), FVector(6, 60, 4), Noir, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le vérin"), S::Cylindre, FVector(0, 0, 25), FVector(6, 6, 40), Metal, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("l'assise"), S::Cube, FVector(0, 0, 48), FVector(50, 50, 8), Noir, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le dossier"), S::Cube, FVector(-23, 0, 82), FVector(6, 48, 55), Noir, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("l'accoudoir gauche"), S::Cube, FVector(0, -27, 64), FVector(35, 4, 4), Metal, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("l'accoudoir droit"), S::Cube, FVector(0, 27, 64), FVector(35, 4, 4), Metal, T::Tournevis));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("reunion"); D.Name = TEXT("Table de réunion MEETING MAXIMUS"); D.CartonSize = ECartonSize::Grand; D.NumCartons = 2; D.Price = 300; D.SpeedFactor = 0.5f; D.bHome = false; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le pied 1"), S::Cube, FVector(105, 45, 36), FVector(8, 8, 72), Metal, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied 2"), S::Cube, FVector(105, -45, 36), FVector(8, 8, 72), Metal, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied 3"), S::Cube, FVector(-105, 45, 36), FVector(8, 8, 72), Metal, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied 4"), S::Cube, FVector(-105, -45, 36), FVector(8, 8, 72), Metal, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("la poutre gauche"), S::Cube, FVector(0, -45, 66), FVector(202, 4, 8), Metal, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("la poutre droite"), S::Cube, FVector(0, 45, 66), FVector(202, 4, 8), Metal, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le grand plateau"), S::Cube, FVector(0, 0, 73), FVector(240, 110, 5), BoisFonce, T::Mains));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("caisson"); D.Name = TEXT("Caisson CLASS'AIR"); D.CartonSize = ECartonSize::Moyen; D.Price = 90; D.SpeedFactor = 0.85f; D.bHome = false; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le flanc gauche"), S::Cube, FVector(0, -20, 35), FVector(50, 2, 70), Metal, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le flanc droit"), S::Cube, FVector(0, 20, 35), FVector(50, 2, 70), Metal, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le dessus"), S::Cube, FVector(0, 0, 70), FVector(50, 42, 2), Metal, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le tiroir du bas"), S::Cube, FVector(1, 0, 13), FVector(48, 38, 22), TissuGris, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le tiroir du milieu"), S::Cube, FVector(1, 0, 36), FVector(48, 38, 20), TissuGris, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le tiroir du haut"), S::Cube, FVector(1, 0, 58), FVector(48, 38, 20), TissuGris, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("les poignées"), S::Cube, FVector(26, 0, 36), FVector(2, 12, 46), Noir, T::Tournevis));
			List.Add(D);
		}

		// ---- Meubles débloqués plus tard ----
		{
			FFurnitureDef D; D.Id = TEXT("commode"); D.Name = TEXT("Commode TIROIR-CAISSE"); D.CartonSize = ECartonSize::Moyen; D.NumCartons = 2; D.Price = 190; D.SpeedFactor = 0.7f;
			D.Parts.Add(MakePartDef(TEXT("le flanc gauche"), S::Cube, FVector(0, -48, 45), FVector(45, 3, 90), BoisFonce, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le flanc droit"), S::Cube, FVector(0, 48, 45), FVector(45, 3, 90), BoisFonce, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le socle"), S::Cube, FVector(0, 0, 4), FVector(45, 93, 8), BoisFonce, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le dessus"), S::Cube, FVector(0, 0, 91), FVector(48, 100, 3), BoisClair, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le panneau arrière"), S::Cube, FVector(-22, 0, 47), FVector(1, 93, 84), Blanc, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("le tiroir 1"), S::Cube, FVector(2, 0, 20), FVector(42, 90, 24), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le tiroir 2"), S::Cube, FVector(2, 0, 46), FVector(42, 90, 24), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le tiroir 3"), S::Cube, FVector(2, 0, 72), FVector(42, 90, 24), BoisClair, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("les boutons"), S::Cube, FVector(24, 0, 46), FVector(3, 10, 56), Metal, T::Tournevis));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("angle"); D.Name = TEXT("Poste de travail ANGLE DROIT"); D.CartonSize = ECartonSize::Grand; D.NumCartons = 2; D.Price = 340; D.SpeedFactor = 0.5f; D.bHome = false; D.bOffice = true;
			D.Parts.Add(MakePartDef(TEXT("le pied gauche"), S::Cube, FVector(0, -88, 36), FVector(60, 4, 72), Metal, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied central"), S::Cube, FVector(0, 30, 36), FVector(60, 4, 72), Metal, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le pied du retour"), S::Cube, FVector(78, 70, 36), FVector(4, 40, 72), Metal, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le plateau principal"), S::Cube, FVector(0, -28, 74), FVector(70, 124, 3), Blanc, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le plateau du retour"), S::Cube, FVector(40, 60, 74), FVector(150, 56, 3), Blanc, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le voile de fond"), S::Cube, FVector(-30, -28, 50), FVector(3, 110, 36), Blanc, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("le passe-câbles"), S::Cylindre, FVector(-15, -60, 76), FVector(8, 8, 2), Noir, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("l'écran"), S::Cube, FVector(-20, -28, 100), FVector(4, 60, 36), Noir, T::Mains));
			List.Add(D);
		}
		{
			FFurnitureDef D; D.Id = TEXT("superpose"); D.Name = TEXT("Lits superposés DODO DUO"); D.CartonSize = ECartonSize::Grand; D.NumCartons = 3; D.Price = 420; D.SpeedFactor = 0.45f;
			D.Parts.Add(MakePartDef(TEXT("le montant avant gauche"), S::Cube, FVector(95, -48, 85), FVector(6, 6, 170), BoisClair, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le montant avant droit"), S::Cube, FVector(95, 48, 85), FVector(6, 6, 170), BoisClair, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le montant arrière gauche"), S::Cube, FVector(-95, -48, 85), FVector(6, 6, 170), BoisClair, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le montant arrière droit"), S::Cube, FVector(-95, 48, 85), FVector(6, 6, 170), BoisClair, T::CleAllen));
			D.Parts.Add(MakePartDef(TEXT("le cadre du bas"), S::Cube, FVector(0, 0, 25), FVector(190, 96, 10), BoisClair, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le cadre du haut"), S::Cube, FVector(0, 0, 120), FVector(190, 96, 10), BoisClair, T::Tournevis));
			D.Parts.Add(MakePartDef(TEXT("le matelas du bas"), S::Cube, FVector(0, 0, 38), FVector(185, 90, 16), Matelas, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("le matelas du haut"), S::Cube, FVector(0, 0, 133), FVector(185, 90, 16), Matelas, T::Mains));
			D.Parts.Add(MakePartDef(TEXT("la barrière"), S::Cube, FVector(0, 48, 150), FVector(150, 3, 22), BoisClair, T::Marteau));
			D.Parts.Add(MakePartDef(TEXT("l'échelle"), S::Cube, FVector(60, -52, 75), FVector(30, 3, 150), BoisFonce, T::Marteau));
			List.Add(D);
		}

		// Niveau d'équipe à partir duquel chaque meuble apparaît dans les commandes
		const TPair<const TCHAR*, int32> Levels[] = {
			{ TEXT("chaise"), 1 }, { TEXT("tablebasse"), 1 }, { TEXT("lampadaire"), 1 }, { TEXT("caisson"), 1 },
			{ TEXT("table"), 2 }, { TEXT("bureau"), 2 }, { TEXT("fauteuilbureau"), 3 }, { TEXT("biblio"), 4 },
			{ TEXT("lit"), 4 }, { TEXT("commode"), 5 }, { TEXT("canape"), 6 }, { TEXT("reunion"), 7 },
			{ TEXT("armoire"), 8 }, { TEXT("angle"), 9 }, { TEXT("superpose"), 10 },
		};
		for (FFurnitureDef& D : List)
		{
			ComputeBounds(D);
			for (const TPair<const TCHAR*, int32>& L : Levels)
			{
				if (D.Id == FName(L.Key)) { D.RequiredLevel = L.Value; }
			}
		}
		return List;
	}

	FClientDef MakeClientDef(const TCHAR* Name, EClientKind Kind, int32 Demands, const TCHAR* Pitch, const TCHAR* Happy, const TCHAR* Angry, const TCHAR* Complaint)
	{
		FClientDef D;
		D.Name = Name;
		D.Kind = Kind;
		D.Demands = Demands;
		D.Pitch = Pitch;
		D.HappyQuote = Happy;
		D.AngryQuote = Angry;
		D.Complaint = Complaint;
		return D;
	}

	TArray<FClientDef> BuildClients()
	{
		using namespace LivreurDemand;
		const EClientKind Part = EClientKind::Particulier;
		const EClientKind Ent = EClientKind::Entreprise;
		TArray<FClientDef> L;
		// ---- Particuliers ----
		L.Add(MakeClientDef(TEXT("Jean Bon"), Part, 0,
			TEXT("Fan de charcuterie et de meubles en kit."),
			TEXT("Super boulot ! Vous voulez une tranche de saucisson ?"),
			TEXT("Bon... c'est pas jambon tout ça."),
			TEXT("Prenez votre temps, je coupe du saucisson.")));
		L.Add(MakeClientDef(TEXT("Alex Térieur"), Part, 0,
			TEXT("Vit surtout dehors, mais veut quand même des meubles."),
			TEXT("Génial, je vais enfin rentrer chez moi !"),
			TEXT("Je crois que je vais retourner dehors..."),
			TEXT("Je vous attends dehors, comme d'habitude.")));
		L.Add(MakeClientDef(TEXT("Alain Térieur"), Part, Maniaque,
			TEXT("Le frère d'Alex. Lui, il ne sort jamais et vérifie chaque centimètre."),
			TEXT("Pile à l'endroit prévu. Je suis ému."),
			TEXT("Ce meuble est décalé de 3 cm. JE LE VOIS."),
			TEXT("Attention, chaque meuble a SA place exacte !")));
		L.Add(MakeClientDef(TEXT("Sophie Stiquée"), Part, Perfectionniste | Maniaque,
			TEXT("Très exigeante. Lit la notice avant vous."),
			TEXT("Hmm. Acceptable. Très acceptable même."),
			TEXT("Quelle horreur. Je vais écrire à votre direction."),
			TEXT("J'ai lu la notice trois fois, ne me décevez pas.")));
		L.Add(MakeClientDef(TEXT("Lara Leuse"), Part, Ponctuel | Soigneux,
			TEXT("Râle par principe. Surveille sa montre et ses cartons."),
			TEXT("Bon. Pour une fois, je n'ai rien à redire."),
			TEXT("En retard ET les cartons cabossés ! Typique !"),
			TEXT("Vous êtes où ?! Et faites attention à mes cartons !")));
		L.Add(MakeClientDef(TEXT("Jean Némar"), Part, Ponctuel,
			TEXT("Attend depuis trois semaines. Il en a marre."),
			TEXT("Enfin ! Je n'en ai plus marre !"),
			TEXT("J'en ai MARRE ! Trop long !"),
			TEXT("J'en ai marre d'attendre, dépêchez-vous !")));
		L.Add(MakeClientDef(TEXT("Annie Versaire"), Part, 0,
			TEXT("Les meubles sont un cadeau surprise. Chut !"),
			TEXT("Merci ! La fête sera parfaite !"),
			TEXT("Bon... ça ira pour la fête, j'imagine."),
			TEXT("Vite, les invités arrivent ce soir !")));
		L.Add(MakeClientDef(TEXT("Gérard Menvussa"), Part, Soigneux,
			TEXT("Collectionneur de porcelaine. Tout doit arriver intact."),
			TEXT("Intact ! Vous êtes des artistes."),
			TEXT("Vous avez joué au foot avec mes cartons ?"),
			TEXT("Doucement avec les cartons, hein !")));
		L.Add(MakeClientDef(TEXT("Sarah Croche"), Part, Propre,
			TEXT("S'accroche à la propreté. Pas un bout de carton ne doit traîner."),
			TEXT("Impeccable, même pas une agrafe par terre !"),
			TEXT("Et qui va ramasser tous ces cartons ? Moi ?"),
			TEXT("N'oubliez pas de reprendre les emballages !")));
		L.Add(MakeClientDef(TEXT("Paul Ochon"), Part, Propre,
			TEXT("Maniaque du rangement et du compost."),
			TEXT("Propre et net, j'adore."),
			TEXT("Des cartons partout, quelle pollution !"),
			TEXT("Les emballages vont au recyclage, merci.")));
		L.Add(MakeClientDef(TEXT("Thérèse Ponsable"), Part, Ponctuel | Propre,
			TEXT("Très responsable. Attend la même chose de vous."),
			TEXT("Travail responsable, je valide."),
			TEXT("Irresponsable ! En retard et sale !"),
			TEXT("Je note l'heure d'arrivée, vous savez.")));
		L.Add(MakeClientDef(TEXT("Agathe Zeblouse"), Part, Perfectionniste,
			TEXT("Ne supporte pas qu'on visse un boulon au tournevis."),
			TEXT("Montage parfait, pas un seul faux pas."),
			TEXT("J'ai vu quelqu'un utiliser un marteau sur une vis !"),
			TEXT("Je vous regarde monter, utilisez les bons outils.")));
		L.Add(MakeClientDef(TEXT("Jacques Célère"), Part, Ponctuel,
			TEXT("Toujours pressé. Accélère, accélère !"),
			TEXT("Rapide ! J'adore la vitesse !"),
			TEXT("Trop lent ! Il fallait accélérer !"),
			TEXT("Accélérez, accélérez !")));
		L.Add(MakeClientDef(TEXT("Sam Suffit"), Part, Soigneux | Perfectionniste | Maniaque,
			TEXT("Dit « ça me suffit », mais rien ne lui suffit jamais."),
			TEXT("Bon, ça me suffit. Vraiment. C'est rare."),
			TEXT("Non, ça ne me suffit pas du tout."),
			TEXT("Ce qui me suffirait ? La perfection.")));
		L.Add(MakeClientDef(TEXT("Guy Tare"), Part, 0,
			TEXT("Musicien. Veut juste un endroit pour poser sa guitare."),
			TEXT("Ça mérite une chanson !"),
			TEXT("Ça sonne faux tout ça..."),
			TEXT("Je vous joue un petit air pendant que vous montez ?")));
		L.Add(MakeClientDef(TEXT("Djamal Partout"), Part, Soigneux,
			TEXT("A mal au dos, ne peut rien porter. Comptez sur vous."),
			TEXT("Merci, mon dos vous remercie aussi."),
			TEXT("Rien que de voir ces cartons cabossés, j'ai mal."),
			TEXT("Aïe, rien que de vous voir porter ça j'ai mal.")));

		// ---- Entreprises ----
		L.Add(MakeClientDef(TEXT("Assis-Stance & Cie"), Ent, 0,
			TEXT("Centre d'appels. Il leur faut de quoi s'asseoir."),
			TEXT("Merci, nos conseillers sont enfin assis !"),
			TEXT("Nous allons devoir rappeler le service client."),
			TEXT("Ne quittez pas, votre installation est importante pour nous.")));
		L.Add(MakeClientDef(TEXT("Start-Upé SAS"), Ent, Ponctuel,
			TEXT("Start-up stupéfaite par sa propre croissance. Lève des fonds demain."),
			TEXT("Disruptif ! On vous met dans le pitch deck."),
			TEXT("Pas assez agile. On pivote vers un autre livreur."),
			TEXT("Les investisseurs arrivent, il faut que ce soit prêt !")));
		L.Add(MakeClientDef(TEXT("Open Space Odyssée"), Ent, Maniaque,
			TEXT("Agence de design. Chaque bureau est aligné au laser."),
			TEXT("Alignement parfait. 2001 étoiles."),
			TEXT("Ce bureau casse toute la symétrie de l'open space."),
			TEXT("Notre architecte a tout planifié au millimètre.")));
		L.Add(MakeClientDef(TEXT("Cabinet Dent-Cœur"), Ent, Propre,
			TEXT("Dentistes. Hygiène irréprochable exigée."),
			TEXT("Propre comme un sourire tout neuf !"),
			TEXT("Ça me donne mal aux dents tout ce désordre."),
			TEXT("Pas de poussière dans le cabinet, s'il vous plaît.")));
		L.Add(MakeClientDef(TEXT("Avocats Vocaux & Associés"), Ent, Perfectionniste | Ponctuel,
			TEXT("Cabinet d'avocats bavards. Tout retard sera plaidé."),
			TEXT("Rien à plaider, affaire classée !"),
			TEXT("Objection ! Travail bâclé et en retard !"),
			TEXT("Nous facturons à la minute, vous aussi ?")));
		L.Add(MakeClientDef(TEXT("Compta Bilité SARL"), Ent, Perfectionniste,
			TEXT("Expert-comptables. Comptent chaque vis."),
			TEXT("Le bilan est positif !"),
			TEXT("Vos erreurs passent en pertes et profits."),
			TEXT("Nous comptons chaque erreur, vous savez.")));
		L.Add(MakeClientDef(TEXT("Agence Immo Bile"), Ent, Maniaque | Propre,
			TEXT("Agence immobilière qui fait visiter ses bureaux cet après-midi."),
			TEXT("Prêt pour les visites, merci !"),
			TEXT("Ça me fait une bile pas possible !"),
			TEXT("Les visiteurs arrivent bientôt, tout doit être nickel.")));
		L.Add(MakeClientDef(TEXT("La Boîte à Meeting"), Ent, 0,
			TEXT("Organise des réunions pour décider des prochaines réunions."),
			TEXT("Parfait, on fera une réunion pour vous féliciter."),
			TEXT("On va organiser une réunion de crise..."),
			TEXT("On est en réunion, faites comme chez vous.")));
		L.Add(MakeClientDef(TEXT("Perfection & Fils"), Ent, Ponctuel | Soigneux | Perfectionniste | Maniaque | Propre,
			TEXT("Le client le plus redouté de la ville. Tout doit être parfait."),
			TEXT("Mon père serait fier de vous. Et il est difficile."),
			TEXT("Mon père n'aurait jamais toléré ça."),
			TEXT("Chez nous, l'erreur n'est pas une option.")));
		return L;
	}

	TArray<FHouseDef> BuildHouses()
	{
		TArray<FHouseDef> L;
		int32 District = 0;
		auto H = [&L, &District](float X, float Y, float Yaw, EClientKind Kind, float Depth, float Width, FLinearColor Wall, FLinearColor Roof, const TCHAR* Address)
		{
			FHouseDef D;
			D.Location = FVector(X, Y, 0.f);
			D.Yaw = Yaw;
			D.Kind = Kind;
			D.Depth = Depth;
			D.Width = Width;
			D.WallColor = Wall;
			D.RoofColor = Roof;
			D.Address = Address;
			D.District = District;
			L.Add(D);
		};
		const EClientKind Part = EClientKind::Particulier;
		const EClientKind Ent = EClientKind::Entreprise;
		H(4500.f, 2400.f, -90.f, Part, 1000.f, 1200.f, SRGB(240, 226, 196), SRGB(170, 70, 50), TEXT("3 rue du Tournevis"));
		H(8000.f, 2400.f, -90.f, Part, 1000.f, 1200.f, SRGB(196, 220, 236), SRGB(70, 70, 80), TEXT("7 rue du Tournevis"));
		H(4500.f, -2400.f, 90.f, Part, 1000.f, 1200.f, SRGB(244, 206, 170), SRGB(120, 60, 40), TEXT("4 rue du Tournevis"));
		H(8000.f, -2400.f, 90.f, Part, 1000.f, 1200.f, SRGB(214, 236, 200), SRGB(150, 80, 50), TEXT("8 rue du Tournevis"));
		H(13500.f, 5000.f, 180.f, Part, 1000.f, 1200.f, SRGB(236, 200, 214), SRGB(90, 60, 70), TEXT("12 allée des Chevilles"));
		H(9500.f, -6000.f, 0.f, Part, 1000.f, 1200.f, SRGB(250, 240, 210), SRGB(60, 90, 120), TEXT("5 allée des Chevilles"));
		H(15500.f, 2600.f, -90.f, Ent, 1400.f, 1800.f, SRGB(180, 186, 196), SRGB(50, 54, 60), TEXT("1 avenue de la Clé Allen"));
		H(15500.f, -2700.f, 90.f, Ent, 1400.f, 1800.f, SRGB(160, 176, 190), SRGB(40, 44, 52), TEXT("2 avenue de la Clé Allen"));
		H(13700.f, -6000.f, 180.f, Ent, 1400.f, 1800.f, SRGB(200, 190, 170), SRGB(60, 50, 40), TEXT("14 boulevard du Carton"));

		// Quartier 1 : Quartier des Vis (au nord-ouest)
		District = 1;
		H(1500.f, 11400.f, -90.f, Part, 1000.f, 1200.f, SRGB(250, 222, 180), SRGB(140, 50, 40), TEXT("2 rue des Vis"));
		H(5000.f, 11400.f, -90.f, Part, 1000.f, 1200.f, SRGB(206, 230, 214), SRGB(60, 80, 70), TEXT("6 rue des Vis"));
		H(8500.f, 11400.f, -90.f, Part, 1000.f, 1200.f, SRGB(236, 214, 236), SRGB(100, 60, 90), TEXT("10 rue des Vis"));
		H(2500.f, 6600.f, 90.f, Part, 1000.f, 1200.f, SRGB(255, 240, 200), SRGB(160, 90, 40), TEXT("3 rue des Vis"));
		H(6800.f, 6600.f, 90.f, Ent, 1400.f, 1800.f, SRGB(190, 200, 214), SRGB(50, 60, 80), TEXT("9 rue des Vis"));

		// Quartier 2 : Zone d'activités du Boulon (au sud-est)
		District = 2;
		H(14500.f, -11400.f, 90.f, Ent, 1400.f, 1800.f, SRGB(170, 180, 170), SRGB(40, 60, 45), TEXT("3 zone du Boulon"));
		H(18500.f, -11400.f, 90.f, Ent, 1400.f, 1800.f, SRGB(210, 200, 180), SRGB(80, 60, 40), TEXT("7 zone du Boulon"));
		H(17500.f, -6600.f, -90.f, Part, 1000.f, 1200.f, SRGB(244, 230, 210), SRGB(120, 40, 40), TEXT("8 zone du Boulon"));

		// Quartier 3 : Les Hauts de Charnière (au nord-est)
		District = 3;
		H(14500.f, 11400.f, -90.f, Part, 1000.f, 1200.f, SRGB(230, 240, 250), SRGB(40, 70, 120), TEXT("4 les Hauts de Charnière"));
		H(18200.f, 11400.f, -90.f, Ent, 1400.f, 1800.f, SRGB(220, 210, 230), SRGB(70, 50, 90), TEXT("8 les Hauts de Charnière"));
		H(17000.f, 6600.f, 90.f, Part, 1000.f, 1200.f, SRGB(250, 230, 190), SRGB(150, 100, 30), TEXT("5 les Hauts de Charnière"));
		return L;
	}
}

const TArray<FFurnitureDef>& LivreurData::GetFurniture()
{
	static const TArray<FFurnitureDef> List = BuildFurniture();
	return List;
}

const FFurnitureDef* LivreurData::FindFurniture(FName Id)
{
	for (const FFurnitureDef& D : GetFurniture())
	{
		if (D.Id == Id)
		{
			return &D;
		}
	}
	return nullptr;
}

const TArray<FClientDef>& LivreurData::GetClients()
{
	static const TArray<FClientDef> List = BuildClients();
	return List;
}

const FClientDef* LivreurData::GetClient(int32 Index)
{
	const TArray<FClientDef>& L = GetClients();
	return L.IsValidIndex(Index) ? &L[Index] : nullptr;
}

const TArray<FHouseDef>& LivreurData::GetHouses()
{
	static const TArray<FHouseDef> List = BuildHouses();
	return List;
}

const TArray<FLinearColor>& LivreurData::SkinPalette()
{
	static const TArray<FLinearColor> L = {
		SRGB(255, 224, 196), SRGB(240, 196, 160), SRGB(222, 170, 130), SRGB(190, 130, 90),
		SRGB(150, 98, 62), SRGB(110, 70, 44), SRGB(76, 48, 30)
	};
	return L;
}

const TArray<FLinearColor>& LivreurData::ClothPalette()
{
	static const TArray<FLinearColor> L = {
		SRGB(230, 110, 20), SRGB(210, 40, 40), SRGB(240, 200, 30), SRGB(60, 160, 60),
		SRGB(30, 110, 200), SRGB(20, 40, 90), SRGB(120, 60, 170), SRGB(240, 120, 170),
		SRGB(240, 240, 240), SRGB(120, 120, 120), SRGB(30, 30, 30), SRGB(120, 80, 50)
	};
	return L;
}

int32 LivreurData::NumHatTypes() { return 6; }
FString LivreurData::HatName(int32 Type)
{
	static const TCHAR* Names[] = { TEXT("Aucun"), TEXT("Casquette"), TEXT("Casque de chantier"), TEXT("Bonnet"), TEXT("Haut-de-forme"), TEXT("Bob") };
	return Names[FMath::Clamp(Type, 0, 5)];
}

int32 LivreurData::NumAccessories() { return 5; }
FString LivreurData::AccessoryName(int32 Type)
{
	static const TCHAR* Names[] = { TEXT("Aucun"), TEXT("Lunettes"), TEXT("Moustache"), TEXT("Barbe"), TEXT("Nez de clown") };
	return Names[FMath::Clamp(Type, 0, 4)];
}

int32 LivreurData::NumBodyTypes() { return 3; }
FString LivreurData::BodyName(int32 Type)
{
	static const TCHAR* Names[] = { TEXT("Mince"), TEXT("Normale"), TEXT("Costaud") };
	return Names[FMath::Clamp(Type, 0, 2)];
}

int32 LivreurData::NumGenders() { return 2; }
FString LivreurData::GenderName(int32 Gender)
{
	return Gender == 1 ? TEXT("Femme") : TEXT("Homme");
}

int32 LivreurData::NumHairStyles() { return 8; }
FString LivreurData::HairName(int32 Style)
{
	static const TCHAR* Names[] = { TEXT("Rasé"), TEXT("Court"), TEXT("Mi-long"), TEXT("Long"), TEXT("Queue de cheval"), TEXT("Chignon"), TEXT("Bouclé"), TEXT("Crête") };
	return Names[FMath::Clamp(Style, 0, 7)];
}

const TArray<FLinearColor>& LivreurData::HairPalette()
{
	static const TArray<FLinearColor> L = {
		SRGB(25, 20, 18), SRGB(70, 42, 24), SRGB(120, 75, 40), SRGB(185, 120, 60),
		SRGB(235, 205, 130), SRGB(170, 60, 30), SRGB(200, 200, 205), SRGB(240, 120, 180), SRGB(60, 120, 230)
	};
	return L;
}

const TArray<FLinearColor>& LivreurData::EyePalette()
{
	static const TArray<FLinearColor> L = {
		SRGB(20, 20, 22), SRGB(90, 55, 30), SRGB(60, 120, 200), SRGB(70, 140, 80), SRGB(130, 130, 140)
	};
	return L;
}

FLivreurAppearance LivreurData::MakeRandomAppearance(FRandomStream& Stream)
{
	FLivreurAppearance A;
	const TArray<FLinearColor>& Skins = SkinPalette();
	const TArray<FLinearColor>& Cloth = ClothPalette();
	A.SkinColor = Skins[Stream.RandRange(0, Skins.Num() - 1)];
	A.ShirtColor = Cloth[Stream.RandRange(0, Cloth.Num() - 1)];
	A.PantsColor = Cloth[Stream.RandRange(0, Cloth.Num() - 1)];
	A.HatColor = Cloth[Stream.RandRange(0, Cloth.Num() - 1)];
	A.HatType = (uint8)Stream.RandRange(0, NumHatTypes() - 1);
	A.FaceAccessory = (uint8)Stream.RandRange(0, NumAccessories() - 1);
	A.BodyType = (uint8)Stream.RandRange(0, NumBodyTypes() - 1);
	A.Gender = (uint8)Stream.RandRange(0, 1);
	// Coiffures plus probables selon le genre (mais tout est permis)
	static const uint8 HairMan[] = { 0, 1, 1, 1, 2, 6, 7, 3 };
	static const uint8 HairWoman[] = { 3, 3, 4, 4, 5, 2, 6, 1 };
	A.HairStyle = A.Gender == 1 ? HairWoman[Stream.RandRange(0, 7)] : HairMan[Stream.RandRange(0, 7)];
	const TArray<FLinearColor>& Hairs = HairPalette();
	A.HairColor = Hairs[Stream.RandRange(0, Stream.FRand() < 0.85f ? 6 : Hairs.Num() - 1)];
	const TArray<FLinearColor>& Eyes = EyePalette();
	A.EyeColor = Eyes[Stream.RandRange(0, Eyes.Num() - 1)];
	if (A.Gender == 1 && (A.FaceAccessory == 2 || A.FaceAccessory == 3))
	{
		A.FaceAccessory = Stream.FRand() < 0.5f ? 0 : 1; // pas de barbe tirée au hasard pour les PNJ femmes
	}
	return A;
}

FLivreurAppearance LivreurData::MakeClientAppearance(int32 ClientIndex)
{
	FRandomStream Stream(ClientIndex * 7919 + 131);
	FLivreurAppearance A = MakeRandomAppearance(Stream);
	if (const FClientDef* Def = GetClient(ClientIndex))
	{
		A.Name = Def->Name;
		if (Def->Kind == EClientKind::Particulier)
		{
			// Le genre du PNJ suit son prénom
			static const TCHAR* Feminine[] = { TEXT("Sophie"), TEXT("Lara"), TEXT("Annie"), TEXT("Sarah"), TEXT("Thérèse"), TEXT("Agathe") };
			bool bFemme = false;
			for (const TCHAR* First : Feminine) { bFemme |= Def->Name.StartsWith(First); }
			const uint8 NewGender = bFemme ? 1 : 0;
			if (NewGender != A.Gender)
			{
				A.Gender = NewGender;
				static const uint8 HairMan[] = { 0, 1, 1, 6, 7 };
				static const uint8 HairWoman[] = { 3, 4, 5, 2, 6 };
				A.HairStyle = bFemme ? HairWoman[ClientIndex % 5] : HairMan[ClientIndex % 5];
				if (bFemme && (A.FaceAccessory == 2 || A.FaceAccessory == 3)) { A.FaceAccessory = 0; }
			}
		}
		if (Def->Kind == EClientKind::Entreprise)
		{
			// Tenue de bureau : costume sombre, chemise claire
			A.ShirtColor = SRGB(40, 44, 60);
			A.PantsColor = SRGB(30, 32, 40);
			if (A.HatType == 2 || A.HatType == 5) { A.HatType = 0; }
		}
		if (CountDemands(Def->Demands) >= 2)
		{
			A.FaceAccessory = 1; // les clients très exigeants portent des lunettes pour tout inspecter
		}
	}
	return A;
}

FString LivreurData::GetToolName(ELivreurTool Tool)
{
	switch (Tool)
	{
	case ELivreurTool::Mains:     return TEXT("Mains");
	case ELivreurTool::Cutter:    return TEXT("Cutter");
	case ELivreurTool::Tournevis: return TEXT("Tournevis");
	case ELivreurTool::CleAllen:  return TEXT("Clé Allen");
	case ELivreurTool::Marteau:   return TEXT("Marteau");
	default:                      return TEXT("?");
	}
}

FString LivreurData::GetStepText(const FFurniturePartDef& Part, int32 StepIndex)
{
	const int32 V = StepIndex % 3;
	const FString& N = Part.Name;
	switch (Part.Tool)
	{
	case ELivreurTool::Mains:
		if (V == 0) return FString(TEXT("Emboîter ")) + N + TEXT(" dans les rainures");
		if (V == 1) return FString(TEXT("Poser ")) + N + TEXT(" en place, sans forcer");
		return FString(TEXT("Clipser ")) + N;
	case ELivreurTool::Tournevis:
		if (V == 0) return FString(TEXT("Fixer ")) + N + TEXT(" avec les vis cruciformes");
		if (V == 1) return FString(TEXT("Visser les charnières de ")) + N;
		return FString(TEXT("Serrer les petites vis à tête cruciforme de ")) + N;
	case ELivreurTool::CleAllen:
		if (V == 0) return FString(TEXT("Serrer ")) + N + TEXT(" avec les vis à six pans creux");
		if (V == 1) return FString(TEXT("Boulonner ")) + N + TEXT(" (empreinte hexagonale)");
		return FString(TEXT("Fixer ")) + N + TEXT(" avec les boulons hexagonaux");
	case ELivreurTool::Marteau:
		if (V == 0) return FString(TEXT("Enfoncer les chevilles en bois de ")) + N;
		if (V == 1) return FString(TEXT("Clouer ")) + N;
		return FString(TEXT("Tapoter ")) + N + TEXT(" pour l'enfoncer à fond");
	default:
		return FString(TEXT("Ouvrir ")) + N;
	}
}

const TArray<int32>& LivreurData::AllDemandFlags()
{
	static const TArray<int32> L = { LivreurDemand::Ponctuel, LivreurDemand::Soigneux, LivreurDemand::Perfectionniste, LivreurDemand::Maniaque, LivreurDemand::Propre };
	return L;
}

FString LivreurData::GetDemandName(int32 Flag)
{
	switch (Flag)
	{
	case LivreurDemand::Ponctuel:        return TEXT("Ponctuel");
	case LivreurDemand::Soigneux:        return TEXT("Soigneux");
	case LivreurDemand::Perfectionniste: return TEXT("Perfectionniste");
	case LivreurDemand::Maniaque:        return TEXT("Maniaque");
	case LivreurDemand::Propre:          return TEXT("Propre");
	default:                             return TEXT("");
	}
}

FString LivreurData::GetDemandDescription(int32 Flag)
{
	switch (Flag)
	{
	case LivreurDemand::Ponctuel:        return TEXT("Le délai doit être respecté");
	case LivreurDemand::Soigneux:        return TEXT("Les cartons doivent arriver intacts");
	case LivreurDemand::Perfectionniste: return TEXT("Aucune erreur d'outil au montage");
	case LivreurDemand::Maniaque:        return TEXT("Placement précis, sans aimantation");
	case LivreurDemand::Propre:          return TEXT("Aucun emballage laissé sur place");
	default:                             return TEXT("");
	}
}

FString LivreurData::DescribeDemands(int32 Demands)
{
	TArray<FString> Names;
	for (int32 Flag : AllDemandFlags())
	{
		if (Demands & Flag)
		{
			Names.Add(GetDemandName(Flag));
		}
	}
	return Names.Num() > 0 ? FString::Join(Names, TEXT(", ")) : FString(TEXT("Aucune (client cool)"));
}

int32 LivreurData::CountDemands(int32 Demands)
{
	int32 Count = 0;
	for (int32 Flag : AllDemandFlags())
	{
		if (Demands & Flag) { ++Count; }
	}
	return Count;
}

FVector LivreurData::GetCartonSize(ECartonSize Size)
{
	switch (Size)
	{
	case ECartonSize::Petit: return FVector(60.f, 45.f, 30.f);
	case ECartonSize::Moyen: return FVector(90.f, 60.f, 38.f);
	default:                 return FVector(125.f, 80.f, 26.f);
	}
}

// ---------------------------------------------------------------------------
// Plan de la ville
// ---------------------------------------------------------------------------

FVector LivreurLayout::DepotCenter() { return FVector(0.f, -2700.f, 0.f); }
FVector LivreurLayout::DepotDeliveryPoint() { return FVector(0.f, -1900.f, 0.f); }
FTransform LivreurLayout::TruckParking() { return FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.f, -1150.f, 150.f)); }
FTransform LivreurLayout::BoardTransform() { return FTransform(FRotator(0.f, 0.f, 0.f), FVector(-1548.f, -2500.f, 0.f)); }
FTransform LivreurLayout::DumpsterTransform(EPackagingKind Kind)
{
	// Panneaux tournés vers -X (vers l'entrée du dépôt)
	return FTransform(FRotator(0.f, 180.f, 0.f), FVector(2050.f, Kind == EPackagingKind::Carton ? -1200.f : -1660.f, 0.f));
}

FVector LivreurLayout::CartonSpawnLocation(int32 Index)
{
	const int32 Col = Index % 5;
	const int32 Row = Index / 5;
	return FVector(-450.f + Col * 200.f, -2250.f - Row * 200.f, 5.f);
}

FTransform LivreurLayout::PlayerSpawn(int32 Index)
{
	const int32 I = Index % 4;
	// Les joueurs apparaissent face au tableau des commandes (mur ouest du dépôt).
	return FTransform(FRotator(0.f, 195.f, 0.f), FVector(-500.f + I * 150.f, -2100.f, 110.f));
}

bool LivreurLayout::IsNearDepot(const FVector& Location)
{
	const FVector C = DepotCenter();
	return FMath::Abs(Location.X - C.X) < 2200.f && Location.Y < -700.f && Location.Y > C.Y - 1200.f;
}

FTransform LivreurLayout::MenuPreviewTransform() { return FTransform(FRotator(0.f, 0.f, 0.f), FVector(0.f, -1300.f, 0.f)); }
FTransform LivreurLayout::MenuCameraTransform()
{
	const FVector CamLoc(330.f, -1150.f, 145.f);
	const FVector LookAt(0.f, -1150.f, 105.f);
	return FTransform((LookAt - CamLoc).Rotation(), CamLoc);
}
FTransform LivreurLayout::MenuTruckTransform() { return FTransform(FRotator(0.f, 70.f, 0.f), FVector(-650.f, -1600.f, 150.f)); }

FTransform LivreurLayout::WorkbenchTransform()
{
	// Contre le mur est du dépôt, tourné vers l'intérieur.
	return FTransform(FRotator(0.f, 180.f, 0.f), FVector(1520.f, -2650.f, 0.f));
}

float LivreurLayout::RoadWidth() { return 1200.f; }

const TArray<FLivreurRoad>& LivreurLayout::GetRoads()
{
	static const TArray<FLivreurRoad> Roads = []()
	{
		TArray<FLivreurRoad> L;
		auto R = [&L](float AX, float AY, float BX, float BY, int32 District, const TCHAR* Name)
		{
			FLivreurRoad Road;
			Road.A = FVector2D(AX, AY);
			Road.B = FVector2D(BX, BY);
			Road.District = District;
			Road.Name = Name;
			L.Add(Road);
		};
		R(-4000.f, 0.f, 21000.f, 0.f, 0, TEXT("Rue du Tournevis"));
		R(11500.f, -9500.f, 11500.f, 9500.f, 0, TEXT("Allée des Chevilles"));
		R(-2000.f, 9000.f, 11500.f, 9000.f, 1, TEXT("Rue des Vis"));
		R(11500.f, -9000.f, 21000.f, -9000.f, 2, TEXT("Zone du Boulon"));
		R(11500.f, 9000.f, 21000.f, 9000.f, 3, TEXT("Les Hauts de Charnière"));
		return L;
	}();
	return Roads;
}

// ---------------------------------------------------------------------------
// Progression
// ---------------------------------------------------------------------------

int32 LivreurProgress::MaxLevel() { return 20; }
int32 LivreurProgress::XPToNext(int32 Level) { return 100 + FMath::Max(0, Level - 1) * 70; }

int32 LivreurProgress::NumDistricts() { return 4; }
int32 LivreurProgress::DistrictUnlockLevel(int32 District)
{
	static const int32 Levels[] = { 1, 3, 6, 9 };
	return Levels[FMath::Clamp(District, 0, 3)];
}
int32 LivreurProgress::DistrictsForLevel(int32 Level)
{
	int32 N = 0;
	for (int32 D = 0; D < NumDistricts(); ++D)
	{
		if (Level >= DistrictUnlockLevel(D)) { N = D + 1; }
	}
	return FMath::Max(1, N);
}
FString LivreurProgress::DistrictName(int32 District)
{
	static const TCHAR* Names[] = { TEXT("Centre-ville"), TEXT("Quartier des Vis"), TEXT("Zone d'activités du Boulon"), TEXT("Les Hauts de Charnière") };
	return Names[FMath::Clamp(District, 0, 3)];
}

int32 LivreurProgress::MaxItemsForLevel(int32 Level)
{
	return FMath::Clamp(1 + (Level + 1) / 2, 1, 7);
}

int32 LivreurProgress::MaxDemandsForLevel(int32 Level, ELivreurDifficulty Difficulty)
{
	int32 Max = Level < 2 ? 1 : (Level < 4 ? 2 : (Level < 7 ? 3 : 5));
	if (Difficulty == ELivreurDifficulty::Facile) { Max = FMath::Min(Max, 2); }
	if (Difficulty == ELivreurDifficulty::Difficile) { Max = FMath::Min(5, Max + 1); }
	return Max;
}

int32 LivreurProgress::NumTiers() { return 3; }

FString LivreurProgress::UpgradeName(EUpgradeKind Kind)
{
	switch (Kind)
	{
	case EUpgradeKind::Outils: return TEXT("Outils");
	case EUpgradeKind::Camion: return TEXT("Camion");
	default:                   return TEXT("Dépôt");
	}
}

FString LivreurProgress::TierDescription(EUpgradeKind Kind, int32 Tier)
{
	switch (Kind)
	{
	case EUpgradeKind::Outils:
		if (Tier == 1) return TEXT("Outils pro (poignées ergonomiques, clé en T) : montage et déballage 20 % plus rapides");
		if (Tier == 2) return TEXT("Visseuse sans fil, jeu de clés et maillet : montage 35 % plus rapide");
		return TEXT("Mallette de compétition (carbone et titane) : montage 2 fois plus rapide");
	case EUpgradeKind::Camion:
		if (Tier == 1) return TEXT("Pare-buffle et moteur gonflé (+10 % de vitesse), suspensions (-25 % de chocs)");
		if (Tier == 2) return TEXT("Turbo, gyrophares et échappements chromés (+20 % de vitesse), sangles (-50 % de chocs)");
		return TEXT("Camion Prestige bleu avec aileron et néons (+30 % de vitesse), caisse suspendue (-70 % de chocs)");
	default:
		if (Tier == 1) return TEXT("Dépôt rénové avec chariot élévateur et service client : +10 % sur chaque paiement");
		if (Tier == 2) return TEXT("Quai automatique (tapis roulant, bras robot) : les cartons sont chargés tout seuls dans le camion garé au dépôt");
		return TEXT("Franchise nationale (toit solaire, enseigne Premium) : +25 % sur les paiements, recyclage à 15 €");
	}
}

int32 LivreurProgress::TierRequiredLevel(EUpgradeKind Kind, int32 Tier)
{
	static const int32 Tools[] = { 2, 5, 8 };
	static const int32 Truck[] = { 3, 6, 10 };
	static const int32 Depot[] = { 2, 4, 7 };
	const int32 I = FMath::Clamp(Tier - 1, 0, 2);
	return Kind == EUpgradeKind::Outils ? Tools[I] : (Kind == EUpgradeKind::Camion ? Truck[I] : Depot[I]);
}

int32 LivreurProgress::TierCost(EUpgradeKind Kind, int32 Tier)
{
	static const int32 Tools[] = { 300, 900, 1800 };
	static const int32 Truck[] = { 600, 1400, 2800 };
	static const int32 Depot[] = { 400, 1000, 2200 };
	const int32 I = FMath::Clamp(Tier - 1, 0, 2);
	return Kind == EUpgradeKind::Outils ? Tools[I] : (Kind == EUpgradeKind::Camion ? Truck[I] : Depot[I]);
}

float LivreurProgress::ToolTimeFactor(int32 ToolTier)
{
	static const float F[] = { 1.f, 0.8f, 0.65f, 0.5f };
	return F[FMath::Clamp(ToolTier, 0, 3)];
}
float LivreurProgress::TruckSpeedFactor(int32 TruckTier)
{
	static const float F[] = { 1.f, 1.1f, 1.2f, 1.3f };
	return F[FMath::Clamp(TruckTier, 0, 3)];
}
float LivreurProgress::TruckDamageFactor(int32 TruckTier)
{
	static const float F[] = { 1.f, 0.75f, 0.5f, 0.3f };
	return F[FMath::Clamp(TruckTier, 0, 3)];
}
float LivreurProgress::DepotPayBonus(int32 DepotTier)
{
	static const float F[] = { 0.f, 0.1f, 0.1f, 0.25f };
	return F[FMath::Clamp(DepotTier, 0, 3)];
}
bool LivreurProgress::DepotAutoLoad(int32 DepotTier) { return DepotTier >= 2; }
int32 LivreurProgress::RecycleValue(int32 DepotTier) { return DepotTier >= 3 ? 15 : 5; }

FString LivreurProgress::DifficultyName(ELivreurDifficulty D)
{
	switch (D)
	{
	case ELivreurDifficulty::Facile:    return TEXT("Facile");
	case ELivreurDifficulty::Difficile: return TEXT("Difficile");
	default:                            return TEXT("Normal");
	}
}

FString LivreurProgress::DifficultyDescription(ELivreurDifficulty D)
{
	switch (D)
	{
	case ELivreurDifficulty::Facile:
		return TEXT("Pas de limite de temps, chocs du camion divisés par deux, clients plus indulgents (erreurs moins pénalisées). Paiements -15 %.");
	case ELivreurDifficulty::Difficile:
		return TEXT("Délais réduits de 25 %, chocs 50 % plus violents, erreurs plus pénalisées et clients plus exigeants. Paiements +30 %, expérience +40 %.");
	default:
		return TEXT("L'expérience prévue : délais normaux, clients exigeants qui arrivent petit à petit.");
	}
}

float LivreurProgress::DifficultyTimeFactor(ELivreurDifficulty D)
{
	return D == ELivreurDifficulty::Facile ? 0.f : (D == ELivreurDifficulty::Difficile ? 0.75f : 1.f);
}
float LivreurProgress::DifficultyRewardFactor(ELivreurDifficulty D)
{
	return D == ELivreurDifficulty::Facile ? 0.85f : (D == ELivreurDifficulty::Difficile ? 1.3f : 1.f);
}
float LivreurProgress::DifficultyXPFactor(ELivreurDifficulty D)
{
	return D == ELivreurDifficulty::Difficile ? 1.4f : 1.f;
}
float LivreurProgress::DifficultyDamageFactor(ELivreurDifficulty D)
{
	return D == ELivreurDifficulty::Facile ? 0.5f : (D == ELivreurDifficulty::Difficile ? 1.5f : 1.f);
}
float LivreurProgress::DifficultyPenaltyFactor(ELivreurDifficulty D)
{
	return D == ELivreurDifficulty::Facile ? 0.5f : (D == ELivreurDifficulty::Difficile ? 1.5f : 1.f);
}
