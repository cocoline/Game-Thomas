#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/SlateTypes.h"
#include "Styling/CoreStyle.h"
#include "Fonts/SlateFontInfo.h"
#include "Templates/Function.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "LivreurAudio.h"

/** Petits utilitaires de style partagés par les menus Slate (aucun asset requis). */
namespace LivreurUI
{
	inline const FSlateBrush* WhiteBrush()
	{
		static FSlateColorBrush Brush(FLinearColor::White);
		return &Brush;
	}

	inline FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		// Les petits textes sont légèrement agrandis pour rester lisibles sur tous les écrans.
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size <= 20 ? Size + 2 : Size);
	}

	// ---- Palette « Meubl'Express » : orange de la marque, bleu nuit, crème ----
	inline FLinearColor Accent() { return FLinearColor(1.f, 0.42f, 0.06f); }
	inline FLinearColor AccentLight() { return FLinearColor(1.f, 0.66f, 0.3f); }
	inline FLinearColor Secondary() { return FLinearColor(0.11f, 0.15f, 0.26f); }
	inline FLinearColor PanelColor() { return FLinearColor(0.02f, 0.03f, 0.065f, 0.9f); }
	inline FLinearColor TextSoft() { return FLinearColor(0.84f, 0.86f, 0.92f); }

	/** Coins arrondis (brosse blanche, teintée par le widget). */
	inline const FSlateBrush* RoundedBrush()
	{
		static FSlateRoundedBoxBrush Brush(FLinearColor::White, 12.f);
		return &Brush;
	}

	inline const FSlateBrush* RoundedBrushLarge()
	{
		static FSlateRoundedBoxBrush Brush(FLinearColor::White, 20.f);
		return &Brush;
	}

	/** Panneau de menu : bleu nuit translucide, coins arrondis et liseré orange. A utiliser avec une teinte blanche. */
	inline const FSlateBrush* PanelBrush()
	{
		static FSlateRoundedBoxBrush Brush(PanelColor(), 22.f, FLinearColor(1.f, 0.45f, 0.1f, 0.6f), 2.f);
		return &Brush;
	}

	/** Style de bouton arrondi (blanc, teinté selon l'état par ButtonColorAndOpacity). */
	inline const FButtonStyle& ButtonStyle()
	{
		static const FButtonStyle Style = FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(FLinearColor::White, 12.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor::White, 12.f))
			.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.82f, 0.82f, 0.82f), 12.f))
			.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.5f, 0.5f, 0.5f, 0.5f), 12.f))
			.SetNormalPadding(FMargin(14.f, 4.f))
			.SetPressedPadding(FMargin(14.f, 6.f, 14.f, 2.f));
		return Style;
	}

	/** Fine barre orange (séparateur, soulignement des titres). */
	inline TSharedRef<SWidget> AccentBar(float Width, float Thickness = 4.f)
	{
		return SNew(SBox)
			.WidthOverride(Width)
			.HeightOverride(Thickness)
			[
				SNew(SBorder)
				.BorderImage(RoundedBrush())
				.BorderBackgroundColor(Accent())
			];
	}

	/**
	 * Bouton de menu. Il est surligné quand il a le focus, ce qui permet de naviguer à la manette
	 * (stick / croix pour se déplacer, A / Croix pour valider). OutButton reçoit le bouton (pour le focus).
	 */
	inline TSharedRef<SWidget> MakeMenuButtonAttr(const TAttribute<FText>& Label, TFunction<void()> OnClick, bool bPrimary,
		float Height, int32 FontSize, TSharedPtr<SButton>* OutButton = nullptr)
	{
		const FLinearColor BaseColor = bPrimary ? Accent() : Secondary();
		TSharedRef<TWeakPtr<SButton>> Self = MakeShared<TWeakPtr<SButton>>();
		TSharedPtr<SButton> Button;
		TSharedRef<SWidget> Result = SNew(SBox)
			.HeightOverride(Height)
			.Padding(FMargin(0.f, 4.f))
			[
				SAssignNew(Button, SButton)
				.ButtonStyle(&ButtonStyle())
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.ButtonColorAndOpacity_Lambda([Self, BaseColor, bPrimary]()
				{
					const TSharedPtr<SButton> B = Self->Pin();
					const bool bFocused = B.IsValid() && B->HasAnyUserFocus().IsSet();
					const bool bHovered = B.IsValid() && B->IsHovered();
					// Survol / focus manette : le bouton s'éclaire (les secondaires passent à l'orange)
					if (bFocused)
					{
						return FSlateColor(bPrimary ? FMath::Lerp(BaseColor, FLinearColor::White, 0.35f) : Accent());
					}
					if (bHovered)
					{
						return FSlateColor(bPrimary ? FMath::Lerp(BaseColor, FLinearColor::White, 0.2f) : FMath::Lerp(BaseColor, Accent(), 0.45f));
					}
					return FSlateColor(BaseColor);
				})
				.OnClicked_Lambda([OnClick]()
				{
					LivreurAudio::PlayUI(ELivreurSound::Click);
					OnClick();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(Label)
					.Font(Font(FontSize, true))
					.ColorAndOpacity(FLinearColor::White)
				]
			];
		*Self = Button;
		if (OutButton)
		{
			*OutButton = Button;
		}
		return Result;
	}

	inline TSharedRef<SWidget> MakeMenuButton(const FString& Label, TFunction<void()> OnClick, bool bPrimary,
		float Height, int32 FontSize, TSharedPtr<SButton>* OutButton = nullptr)
	{
		return MakeMenuButtonAttr(TAttribute<FText>(FText::FromString(Label)), MoveTemp(OnClick), bPrimary, Height, FontSize, OutButton);
	}

	/** Bouton dont le texte change (ex. "Musique : 60 %"). */
	inline TSharedRef<SWidget> MakeDynamicButton(TFunction<FString()> GetLabel, TFunction<void()> OnClick, bool bPrimary,
		float Height, int32 FontSize, TSharedPtr<SButton>* OutButton = nullptr)
	{
		return MakeMenuButtonAttr(TAttribute<FText>::CreateLambda([GetLabel]() { return FText::FromString(GetLabel()); }),
			MoveTemp(OnClick), bPrimary, Height, FontSize, OutButton);
	}

	/** Volume suivant : 0, 20, 40... 100 %, puis retour à 0. */
	inline float NextVolume(float V)
	{
		const int32 Step = FMath::RoundToInt(V * 5.f) + 1;
		return Step > 5 ? 0.f : Step / 5.f;
	}
}
