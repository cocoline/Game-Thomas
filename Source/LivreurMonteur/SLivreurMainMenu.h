#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "LivreurTypes.h"

class ALivreurMenuPlayerController;
class ULivreurGameInstance;
class SWidgetSwitcher;
class SVerticalBox;
class SEditableTextBox;

/** Menu principal : solo, héberger, rejoindre, personnaliser son livreur, aide. */
class SLivreurMainMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLivreurMainMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ALivreurMenuPlayerController>, OwnerPC)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum EPage { Page_Main = 0, Page_Host, Page_Join, Page_Customize, Page_Help, Page_Difficulty, Page_Count };

	ULivreurGameInstance* GetGI() const;
	void ShowPage(EPage Page);
	void ApplyPreview();
	void RebuildServerList();
	FText GetStatusText() const;
	FSlateColor GetStatusColor() const;

	TSharedRef<SWidget> MakeMainPage();
	TSharedRef<SWidget> MakeHostPage();
	TSharedRef<SWidget> MakeJoinPage();
	TSharedRef<SWidget> MakeCustomizePage();
	TSharedRef<SWidget> MakeHelpPage();
	TSharedRef<SWidget> MakeDifficultyPage();
	void LaunchWithDifficulty(ELivreurDifficulty Difficulty);

	TSharedRef<SWidget> MakeButton(const FString& Label, TFunction<void()> OnClick, bool bPrimary = true);
	TSharedRef<SWidget> MakeLabel(const FString& Label, int32 Size = 14, bool bBold = false);
	TSharedRef<SWidget> MakeColorRow(const FString& Label, const TArray<FLinearColor>& Palette, TFunction<void(const FLinearColor&)> Setter);
	TSharedRef<SWidget> MakeCycler(const FString& Label, TFunction<FString()> GetValue, TFunction<void(int32)> OnStep);

	TWeakObjectPtr<ALivreurMenuPlayerController> OwnerPC;
	TSharedPtr<SWidgetSwitcher> Switcher;
	TSharedPtr<SVerticalBox> ServerList;
	TSharedPtr<SEditableTextBox> IpBox;
	TSharedPtr<SEditableTextBox> NameBox;
	TSharedPtr<SEditableTextBox> ServerNameBox;
	FLivreurAppearance Edit;
	int32 HostMaxPlayers = 4;
	int32 LastSerial = -1;

	// Manette : premier bouton de chaque page (reçoit le focus), page en cours de construction.
	TSharedPtr<SWidget> PageFocus[Page_Count];
	/** La page de difficulté lance une partie solo ou une partie hébergée. */
	bool bLaunchAsHost = false;
	int32 BuildingPage = -1;
	EPage CurrentPage = Page_Main;
	void FocusCurrentPage();
};
