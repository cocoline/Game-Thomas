#include "UI/SLivreurPauseMenu.h"
#include "UI/LivreurUIStyle.h"
#include "LivreurPlayerController.h"
#include "LivreurGameInstance.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "InputCoreTypes.h"

void SLivreurPauseMenu::Construct(const FArguments& InArgs)
{
	OwnerPC = InArgs._OwnerPC;

	bool bIsHost = true;
	if (ALivreurPlayerController* PC = OwnerPC.Get())
	{
		bIsHost = PC->HasAuthority();
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(LivreurUI::WhiteBrush())
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(460.f)
			[
				SNew(SBorder)
				.BorderImage(LivreurUI::WhiteBrush())
				.BorderBackgroundColor(LivreurUI::PanelColor())
				.Padding(FMargin(28.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 4.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("PAUSE")))
						.Font(LivreurUI::Font(32, true))
						.ColorAndOpacity(LivreurUI::Accent())
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 14.f))
					[
						SNew(STextBlock)
						.AutoWrapText(true)
						.Font(LivreurUI::Font(13))
						.ColorAndOpacity(LivreurUI::TextSoft())
						.Text(FText::FromString(bIsHost
							? FString(TEXT("Vous êtes l'hôte : en multijoueur, le jeu continue pour les autres livreurs."))
							: FString(TEXT("Vous êtes connecté à la partie d'un autre joueur."))))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeButton(TEXT("Reprendre"), [this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get()) { PC->ClosePauseMenu(); }
						})
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeButton(TEXT("Ramener le camion au dépôt"), [this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get())
							{
								PC->ServerResetTruck();
								PC->ClosePauseMenu();
							}
						}, false)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeButton(TEXT("Abandonner la commande en cours"), [this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get())
							{
								PC->ServerAbandonContract();
								PC->ClosePauseMenu();
							}
						}, false)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeButton(TEXT("Afficher / masquer l'aide (F1)"), [this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get())
							{
								PC->ToggleHelp();
								PC->ClosePauseMenu();
							}
						}, false)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeButton(TEXT("Quitter vers le menu principal"), [this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get())
							{
								if (ULivreurGameInstance* GI = PC->GetGameInstance<ULivreurGameInstance>())
								{
									PC->ClosePauseMenu();
									GI->ReturnToMainMenu();
								}
							}
						}, false)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeButton(TEXT("Quitter le jeu"), [this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get())
							{
								if (ULivreurGameInstance* GI = PC->GetGameInstance<ULivreurGameInstance>())
								{
									GI->QuitGame();
								}
							}
						}, false)
					]
				]
			]
		]
	];
}

TSharedRef<SWidget> SLivreurPauseMenu::MakeButton(const FString& Label, TFunction<void()> OnClick, bool bPrimary)
{
	return SNew(SBox)
		.HeightOverride(48.f)
		.Padding(FMargin(0.f, 4.f))
		[
			SNew(SButton)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.ButtonColorAndOpacity(bPrimary ? LivreurUI::Accent() : FLinearColor(0.25f, 0.28f, 0.35f))
			.OnClicked_Lambda([OnClick]()
			{
				OnClick();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(LivreurUI::Font(15, true))
				.ColorAndOpacity(FLinearColor::White)
			]
		];
}

FReply SLivreurPauseMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::P)
	{
		if (ALivreurPlayerController* PC = OwnerPC.Get())
		{
			PC->ClosePauseMenu();
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}
