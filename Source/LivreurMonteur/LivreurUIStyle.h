#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Styling/CoreStyle.h"
#include "Fonts/SlateFontInfo.h"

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
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	inline FLinearColor Accent() { return FLinearColor(0.95f, 0.42f, 0.03f); }
	inline FLinearColor PanelColor() { return FLinearColor(0.015f, 0.02f, 0.04f, 0.86f); }
	inline FLinearColor TextSoft() { return FLinearColor(0.8f, 0.83f, 0.9f); }
}
