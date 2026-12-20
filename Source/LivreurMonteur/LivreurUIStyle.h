#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Styling/CoreStyle.h"
#include "Fonts/SlateFontInfo.h"
#include "Templates/Function.h"
#include "Widgets/Layout/SBox.h"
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

	inline FLinearColor Accent() { return FLinearColor(0.95f, 0.42f, 0.03f); }
	inline FLinearColor PanelColor() { return FLinearColor(0.015f, 0.02f, 0.04f, 0.86f); }
	inline FLinearColor TextSoft() { return FLinearColor(0.8f, 0.83f, 0.9f); }

	/**
	 * Bouton de menu. Il est surligné quand il a le focus, ce qui permet de naviguer à la manette
	 * (stick / croix pour se déplacer, A / Croix pour valider). OutButton reçoit le bouton (pour le focus).
	 */
	inline TSharedRef<SWidget> MakeMenuButtonAttr(const TAttribute<FText>& Label, TFunction<void()> OnClick, bool bPrimary,
		float Height, int32 FontSize, TSharedPtr<SButton>* OutButton = nullptr)
	{
		const FLinearColor BaseColor = bPrimary ? Accent() : FLinearColor(0.25f, 0.28f, 0.35f);
		TSharedRef<TWeakPtr<SButton>> Self = MakeShared<TWeakPtr<SButton>>();
		TSharedPtr<SButton> Button;
		TSharedRef<SWidget> Result = SNew(SBox)
			.HeightOverride(Height)
			.Padding(FMargin(0.f, 4.f))
			[
				SAssignNew(Button, SButton)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.ButtonColorAndOpacity_Lambda([Self, BaseColor]()
				{
					const TSharedPtr<SButton> B = Self->Pin();
					const bool bFocused = B.IsValid() && B->HasAnyUserFocus().IsSet();
					return FSlateColor(bFocused ? FMath::Lerp(BaseColor, FLinearColor::White, 0.45f) : BaseColor);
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
