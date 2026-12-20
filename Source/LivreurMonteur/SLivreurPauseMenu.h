#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

class ALivreurPlayerController;

/** Menu pause en partie (Échap / P). */
class SLivreurPauseMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLivreurPauseMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ALivreurPlayerController>, OwnerPC)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;

private:
	TSharedRef<SWidget> MakeButton(const FString& Label, TFunction<void()> OnClick, bool bPrimary = true);
	TWeakObjectPtr<ALivreurPlayerController> OwnerPC;
	TSharedPtr<SWidget> FirstButton;
};
