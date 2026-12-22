#include "SLivreurPauseMenu.h"
#include "LivreurUIStyle.h"
#include "LivreurPlayerController.h"
#include "LivreurGameInstance.h"
#include "LivreurAudio.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"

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
				.BorderImage(LivreurUI::PanelBrush())
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(30.f, 26.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 4.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("PAUSE")))
						.Font(LivreurUI::Font(32, true))
						.ColorAndOpacity(FLinearColor::White)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(FMargin(0.f, 2.f, 0.f, 10.f))
					[
						LivreurUI::AccentBar(90.f)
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
						MakeButton(TEXT("Afficher / masquer l'aide (F1 / Vue)"), [this]()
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
						LivreurUI::MakeDynamicButton([]() { return FString::Printf(TEXT("Musique : %d %%"), FMath::RoundToInt(LivreurAudio::GetMusicVolume() * 100.f)); },
						[this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get())
							{
								if (ULivreurGameInstance* GI = PC->GetGameInstance<ULivreurGameInstance>())
								{
									GI->SetVolumes(LivreurUI::NextVolume(LivreurAudio::GetMusicVolume()), LivreurAudio::GetSfxVolume());
								}
							}
						}, false, 48.f, 15)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						LivreurUI::MakeDynamicButton([]() { return FString::Printf(TEXT("Effets sonores : %d %%"), FMath::RoundToInt(LivreurAudio::GetSfxVolume() * 100.f)); },
						[this]()
						{
							if (ALivreurPlayerController* PC = OwnerPC.Get())
							{
								if (ULivreurGameInstance* GI = PC->GetGameInstance<ULivreurGameInstance>())
								{
									GI->SetVolumes(LivreurAudio::GetMusicVolume(), LivreurUI::NextVolume(LivreurAudio::GetSfxVolume()));
								}
							}
						}, false, 48.f, 15)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						LivreurUI::MakeDynamicButton([]()
						{
							static const TCHAR* Names[] = { TEXT("Basse"), TEXT("Moyenne"), TEXT("Haute"), TEXT("Épique") };
							const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
							const int32 Level = Settings ? Settings->GetOverallScalabilityLevel() : -1;
							return FString::Printf(TEXT("Qualité graphique : %s"), Level >= 0 && Level <= 3 ? Names[Level] : TEXT("Personnalisée"));
						},
						[]()
						{
							if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
							{
								const int32 Level = Settings->GetOverallScalabilityLevel();
								Settings->SetOverallScalabilityLevel(Level < 0 || Level >= 3 ? 0 : Level + 1);
								Settings->ApplySettings(false);
								Settings->SaveSettings();
							}
						}, false, 48.f, 15)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						LivreurUI::MakeDynamicButton([]()
						{
							const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
							const float Limit = Settings ? Settings->GetFrameRateLimit() : 0.f;
							return Limit > 0.f ? FString::Printf(TEXT("Images par seconde : %d max"), FMath::RoundToInt(Limit)) : FString(TEXT("Images par seconde : illimité"));
						},
						[]()
						{
							if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
							{
								const float Limit = Settings->GetFrameRateLimit();
								const float Next = Limit <= 0.f ? 30.f : (Limit < 45.f ? 60.f : (Limit < 90.f ? 120.f : 0.f));
								Settings->SetFrameRateLimit(Next);
								Settings->ApplySettings(false);
								Settings->SaveSettings();
							}
						}, false, 48.f, 15)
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
	TSharedPtr<SButton> Button;
	TSharedRef<SWidget> Result = LivreurUI::MakeMenuButton(Label, MoveTemp(OnClick), bPrimary, 48.f, 15, &Button);
	if (!FirstButton.IsValid())
	{
		FirstButton = Button; // "Reprendre" : focus par défaut pour la manette
	}
	return Result;
}

FReply SLivreurPauseMenu::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	if (FirstButton.IsValid())
	{
		return FReply::Handled().SetUserFocus(FirstButton.ToSharedRef(), EFocusCause::SetDirectly);
	}
	return SCompoundWidget::OnFocusReceived(MyGeometry, InFocusEvent);
}

FReply SLivreurPauseMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::P || Key == EKeys::Gamepad_Special_Right || Key == EKeys::Gamepad_FaceButton_Right)
	{
		if (ALivreurPlayerController* PC = OwnerPC.Get())
		{
			PC->ClosePauseMenu();
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}
