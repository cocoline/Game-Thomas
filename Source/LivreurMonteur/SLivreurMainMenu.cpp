#include "SLivreurMainMenu.h"
#include "LivreurUIStyle.h"
#include "LivreurMenuPlayerController.h"
#include "LivreurGameInstance.h"
#include "LivreurMannequin.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "SocketSubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "IPAddress.h"

namespace
{
	FString GetLocalIp()
	{
		if (ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		{
			bool bCanBind = false;
			TSharedRef<FInternetAddr> Addr = Sockets->GetLocalHostAddr(*GLog, bCanBind);
			if (Addr->IsValid())
			{
				return Addr->ToString(false);
			}
		}
		return TEXT("inconnue");
	}
}

void SLivreurMainMenu::Construct(const FArguments& InArgs)
{
	OwnerPC = InArgs._OwnerPC;
	if (ULivreurGameInstance* GI = GetGI())
	{
		Edit = GI->GetAppearance();
	}

	// Pages construites dans l'ordre : le premier bouton de chacune reçoit le focus manette.
	BuildingPage = Page_Main;      const TSharedRef<SWidget> MainPage = MakeMainPage();
	BuildingPage = Page_Host;      const TSharedRef<SWidget> HostPage = MakeHostPage();
	BuildingPage = Page_Join;      const TSharedRef<SWidget> JoinPage = MakeJoinPage();
	BuildingPage = Page_Customize; const TSharedRef<SWidget> CustomizePage = MakeCustomizePage();
	BuildingPage = Page_Help;      const TSharedRef<SWidget> HelpPage = MakeHelpPage();
	BuildingPage = Page_Difficulty; const TSharedRef<SWidget> DifficultyPage = MakeDifficultyPage();
	BuildingPage = -1;

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Fill)
		.Padding(FMargin(50.f, 36.f))
		[
			SNew(SBox)
			.WidthOverride(600.f)
			[
				SNew(SBorder)
				.BorderImage(LivreurUI::PanelBrush())
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(32.f, 28.f))
				[
					SNew(SVerticalBox)
					// En-tête : pastille logo + nom du jeu sur deux lignes
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 16.f, 0.f))
						[
							SNew(SBox)
							.WidthOverride(72.f)
							.HeightOverride(72.f)
							[
								SNew(SBorder)
								.BorderImage(LivreurUI::RoundedBrushLarge())
								.BorderBackgroundColor(LivreurUI::Accent())
								.HAlign(HAlign_Center)
								.VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("ME")))
									.Font(LivreurUI::Font(30, true))
									.ColorAndOpacity(FLinearColor::White)
								]
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("MEUBL'EXPRESS")))
								.Font(LivreurUI::Font(40, true))
								.ColorAndOpacity(FLinearColor::White)
								.ShadowOffset(FVector2D(2.f, 2.f))
								.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f))
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("LIVREURS  &  MONTEURS")))
								.Font(LivreurUI::Font(15, true))
								.ColorAndOpacity(LivreurUI::AccentLight())
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f, 0.f, 8.f)).HAlign(HAlign_Left)
					[
						LivreurUI::AccentBar(120.f)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 18.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("On livre, on visse, on sourit.")))
						.Font(LivreurUI::Font(15))
						.ColorAndOpacity(LivreurUI::TextSoft())
					]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SAssignNew(Switcher, SWidgetSwitcher)
						+ SWidgetSwitcher::Slot()[ MainPage ]
						+ SWidgetSwitcher::Slot()[ HostPage ]
						+ SWidgetSwitcher::Slot()[ JoinPage ]
						+ SWidgetSwitcher::Slot()[ CustomizePage ]
						+ SWidgetSwitcher::Slot()[ HelpPage ]
						+ SWidgetSwitcher::Slot()[ DifficultyPage ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.AutoWrapText(true)
						.Font(LivreurUI::Font(13))
						.Text_Lambda([this]() { return GetStatusText(); })
						.ColorAndOpacity_Lambda([this]() { return GetStatusColor(); })
					]
				]
			]
		]
	];
}

ULivreurGameInstance* SLivreurMainMenu::GetGI() const
{
	ALivreurMenuPlayerController* PC = OwnerPC.Get();
	return PC ? PC->GetGameInstance<ULivreurGameInstance>() : nullptr;
}

void SLivreurMainMenu::ShowPage(EPage Page)
{
	CurrentPage = Page;
	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex((int32)Page);
	}
	FocusCurrentPage();
}

void SLivreurMainMenu::FocusCurrentPage()
{
	const TSharedPtr<SWidget>& Target = PageFocus[(int32)CurrentPage];
	if (Target.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocus(Target, EFocusCause::SetDirectly);
	}
}

FReply SLivreurMainMenu::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	// Le menu reçoit le focus à l'ouverture : on le passe au premier bouton de la page (navigation manette).
	const TSharedPtr<SWidget>& Target = PageFocus[(int32)CurrentPage];
	if (Target.IsValid())
	{
		return FReply::Handled().SetUserFocus(Target.ToSharedRef(), EFocusCause::SetDirectly);
	}
	return SCompoundWidget::OnFocusReceived(MyGeometry, InFocusEvent);
}

FReply SLivreurMainMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if ((Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Escape) && CurrentPage != Page_Main)
	{
		if (CurrentPage == Page_Customize)
		{
			// Retour = annuler les modifications non enregistrées
			if (ULivreurGameInstance* GI = GetGI()) { Edit = GI->GetAppearance(); }
			ApplyPreview();
		}
		ShowPage(Page_Main);
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

void SLivreurMainMenu::ApplyPreview()
{
	if (ALivreurMenuPlayerController* PC = OwnerPC.Get())
	{
		if (AMannequinActor* Preview = PC->GetPreview())
		{
			Preview->SetAppearance(Edit);
		}
	}
}

FText SLivreurMainMenu::GetStatusText() const
{
	const ULivreurGameInstance* GI = GetGI();
	if (!GI)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(GI->LastError.IsEmpty() ? GI->StatusMessage : GI->LastError);
}

FSlateColor SLivreurMainMenu::GetStatusColor() const
{
	const ULivreurGameInstance* GI = GetGI();
	return (GI && !GI->LastError.IsEmpty()) ? FSlateColor(FLinearColor(1.f, 0.35f, 0.3f)) : FSlateColor(LivreurUI::TextSoft());
}

void SLivreurMainMenu::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (const ULivreurGameInstance* GI = GetGI())
	{
		if (GI->GetSearchSerial() != LastSerial)
		{
			LastSerial = GI->GetSearchSerial();
			RebuildServerList();
		}
	}
}

// ---------------------------------------------------------------------------
// Briques
// ---------------------------------------------------------------------------

TSharedRef<SWidget> SLivreurMainMenu::MakeButton(const FString& Label, TFunction<void()> OnClick, bool bPrimary)
{
	TSharedPtr<SButton> Button;
	TSharedRef<SWidget> Result = LivreurUI::MakeMenuButton(Label, MoveTemp(OnClick), bPrimary, 50.f, 16, &Button);
	if (BuildingPage >= 0 && BuildingPage < Page_Count && !PageFocus[BuildingPage].IsValid())
	{
		PageFocus[BuildingPage] = Button;
	}
	return Result;
}

TSharedRef<SWidget> SLivreurMainMenu::MakeLabel(const FString& Label, int32 Size, bool bBold)
{
	return SNew(STextBlock)
		.Text(FText::FromString(Label))
		.Font(LivreurUI::Font(Size, bBold))
		.AutoWrapText(true)
		.ColorAndOpacity(LivreurUI::TextSoft());
}

TSharedRef<SWidget> SLivreurMainMenu::MakeColorRow(const FString& Label, const TArray<FLinearColor>& Palette, TFunction<void(const FLinearColor&)> Setter)
{
	TSharedRef<SWrapBox> Wrap = SNew(SWrapBox).UseAllottedSize(true);
	for (const FLinearColor& Color : Palette)
	{
		Wrap->AddSlot()
		.Padding(2.f)
		[
			SNew(SBox)
			.WidthOverride(30.f)
			.HeightOverride(30.f)
			[
				SNew(SButton)
				.ButtonStyle(&LivreurUI::ButtonStyle())
				.ButtonColorAndOpacity(Color)
				.OnClicked_Lambda([this, Color, Setter]()
				{
					Setter(Color);
					ApplyPreview();
					return FReply::Handled();
				})
			]
		];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(130.f)
			[
				MakeLabel(Label, 14)
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			Wrap
		];
}

TSharedRef<SWidget> SLivreurMainMenu::MakeCycler(const FString& Label, TFunction<FString()> GetValue, TFunction<void(int32)> OnStep)
{
	auto Arrow = [this, OnStep](int32 Dir, const TCHAR* Glyph) -> TSharedRef<SWidget>
	{
		return SNew(SBox)
			.WidthOverride(42.f)
			.HeightOverride(34.f)
			[
				SNew(SButton)
				.ButtonStyle(&LivreurUI::ButtonStyle())
				.ButtonColorAndOpacity(LivreurUI::Secondary())
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.OnClicked_Lambda([this, OnStep, Dir]()
				{
					OnStep(Dir);
					ApplyPreview();
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Text(FText::FromString(Glyph)).Font(LivreurUI::Font(15, true))
				]
			];
	};
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(130.f)
			[
				MakeLabel(Label, 14)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			Arrow(-1, TEXT("<"))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Font(LivreurUI::Font(15, true))
			.ColorAndOpacity(FLinearColor::White)
			.Text_Lambda([GetValue]() { return FText::FromString(GetValue()); })
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			Arrow(1, TEXT(">"))
		];
}

// ---------------------------------------------------------------------------
// Pages
// ---------------------------------------------------------------------------

TSharedRef<SWidget> SLivreurMainMenu::MakeMainPage()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Jouer en solo"), [this]()
			{
				bLaunchAsHost = false;
				ShowPage(Page_Difficulty);
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Héberger une partie (multijoueur)"), [this]() { ShowPage(Page_Host); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Rejoindre une partie"), [this]()
			{
				ShowPage(Page_Join);
				if (ULivreurGameInstance* GI = GetGI()) { GI->FindLanGames(); }
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Personnaliser mon personnage"), [this]()
			{
				if (ULivreurGameInstance* GI = GetGI())
				{
					Edit = GI->GetAppearance();
					if (NameBox.IsValid()) { NameBox->SetText(FText::FromString(Edit.Name)); }
				}
				ApplyPreview();
				ShowPage(Page_Customize);
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Comment jouer"), [this]() { ShowPage(Page_Help); }, false)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Quitter"), [this]()
			{
				if (ULivreurGameInstance* GI = GetGI()) { GI->QuitGame(); }
			}, false)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 16.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Font(LivreurUI::Font(14))
			.ColorAndOpacity(LivreurUI::TextSoft())
			.AutoWrapText(true)
			.Text_Lambda([this]()
			{
				int32 Money = 0, Completed = 0;
				float Rep = 3.f;
				FString Name;
				if (const ULivreurGameInstance* GI = GetGI())
				{
					GI->LoadCareer(Money, Rep, Completed);
					Name = GI->GetAppearance().Name;
				}
				int32 Level = 1, XP = 0;
				if (const ULivreurGameInstance* GI = GetGI())
				{
					Level = GI->GetPlayerLevel();
					XP = GI->GetPlayerXP();
				}
				return FText::FromString(FString::Printf(TEXT("Livreur : %s — niveau %d (%d / %d XP)\nCarrière (en solo / en tant qu'hôte) : %s — réputation %.1f/5 — %d livraison(s)"),
					*Name, Level, XP, LivreurProgress::XPToNext(Level), *LivreurStatics::FormatMoney(Money), Rep, Completed));
			})
		];
}

TSharedRef<SWidget> SLivreurMainMenu::MakeHostPage()
{
	const ULivreurGameInstance* GI = GetGI();
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))
		[
			MakeLabel(TEXT("HÉBERGER UNE PARTIE"), 20, true)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeLabel(TEXT("Nom de la partie"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 10.f))
		[
			SAssignNew(ServerNameBox, SEditableTextBox)
			.Text(FText::FromString(GI ? GI->GetLastServerName() : FString(TEXT("Partie Meubl'Express"))))
			.Font(LivreurUI::Font(15))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			MakeCycler(TEXT("Joueurs max"),
				[this]() { return FString::FromInt(HostMaxPlayers); },
				[this](int32 Dir) { HostMaxPlayers = FMath::Clamp(HostMaxPlayers + Dir, 2, 4); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
		[
			MakeLabel(FString::Printf(TEXT("Vous serez l'hôte (serveur sur votre machine). Vos amis vous trouvent dans « Rejoindre > Rechercher en LAN », "
				"ou entrent votre adresse IP : %s (port UDP 7777). Pour jouer par Internet, ouvrez le port 7777 UDP sur votre box "
				"ou activez Steam (voir README)."), *GetLocalIp()), 13)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Choisir la difficulté et lancer"), [this]()
			{
				bLaunchAsHost = true;
				ShowPage(Page_Difficulty);
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Retour"), [this]() { ShowPage(Page_Main); }, false)
		];
}

TSharedRef<SWidget> SLivreurMainMenu::MakeJoinPage()
{
	const ULivreurGameInstance* GI = GetGI();
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))
		[
			MakeLabel(TEXT("REJOINDRE UNE PARTIE"), 20, true)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeLabel(TEXT("Adresse IP de l'hôte"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 4.f))
		[
			SAssignNew(IpBox, SEditableTextBox)
			.Text(FText::FromString(GI ? GI->GetLastJoinAddress() : FString(TEXT("127.0.0.1"))))
			.Font(LivreurUI::Font(15))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Rejoindre par IP"), [this]()
			{
				if (ULivreurGameInstance* GI2 = GetGI())
				{
					GI2->JoinByAddress(IpBox.IsValid() ? IpBox->GetText().ToString() : FString());
				}
			})
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Rechercher en réseau local (LAN)"), [this]()
			{
				if (ULivreurGameInstance* GI2 = GetGI()) { GI2->FindLanGames(); }
			}, false)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 8.f, 0.f, 4.f))
		[
			MakeLabel(TEXT("Parties trouvées :"), 14, true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(ServerList, SVerticalBox)
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Retour"), [this]() { ShowPage(Page_Main); }, false)
		];
}

void SLivreurMainMenu::RebuildServerList()
{
	if (!ServerList.IsValid())
	{
		return;
	}
	ServerList->ClearChildren();
	const ULivreurGameInstance* GI = GetGI();
	if (!GI)
	{
		return;
	}
	for (const FLivreurServerEntry& E : GI->GetSearchResults())
	{
		const int32 Index = E.SearchIndex;
		ServerList->AddSlot()
		.AutoHeight()
		.Padding(FMargin(0.f, 2.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				MakeLabel(FString::Printf(TEXT("%s  (%s)  %d/%d joueurs  %d ms"), *E.ServerName, *E.HostName, E.Players, E.MaxPlayers, E.Ping), 13)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(130.f)
				[
					MakeButton(TEXT("Rejoindre"), [this, Index]()
					{
						if (ULivreurGameInstance* GI2 = GetGI()) { GI2->JoinSearchResult(Index); }
					})
				]
			]
		];
	}
}

TSharedRef<SWidget> SLivreurMainMenu::MakeCustomizePage()
{
	using namespace LivreurData;
	return SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))
			[
				MakeLabel(TEXT("PERSONNALISER MON PERSONNAGE"), 20, true)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(130.f)[ MakeLabel(TEXT("Nom")) ]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SAssignNew(NameBox, SEditableTextBox)
					.Text(FText::FromString(Edit.Name))
					.Font(LivreurUI::Font(15))
					.OnTextChanged_Lambda([this](const FText& NewText) { Edit.Name = NewText.ToString().Left(20); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 2.f))
			[
				MakeCycler(TEXT("Genre"),
					[this]() { return GenderName(Edit.Gender); },
					[this](int32 Dir)
					{
						Edit.Gender = (uint8)((Edit.Gender + Dir + NumGenders()) % NumGenders());
						// Le nom par défaut suit le genre choisi
						if (Edit.Name == TEXT("Livreur") && Edit.Gender == 1) { Edit.Name = TEXT("Livreuse"); }
						else if (Edit.Name == TEXT("Livreuse") && Edit.Gender == 0) { Edit.Name = TEXT("Livreur"); }
						if (NameBox.IsValid()) { NameBox->SetText(FText::FromString(Edit.Name)); }
					})
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f))
			[
				MakeColorRow(TEXT("Peau"), SkinPalette(), [this](const FLinearColor& C) { Edit.SkinColor = C; })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f))
			[
				MakeCycler(TEXT("Coiffure"),
					[this]() { return HairName(Edit.HairStyle); },
					[this](int32 Dir) { const int32 N = NumHairStyles(); Edit.HairStyle = (uint8)((Edit.HairStyle + Dir + N) % N); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f))
			[
				MakeColorRow(TEXT("Cheveux"), HairPalette(), [this](const FLinearColor& C) { Edit.HairColor = C; })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f))
			[
				MakeColorRow(TEXT("Yeux"), EyePalette(), [this](const FLinearColor& C) { Edit.EyeColor = C; })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f))
			[
				MakeColorRow(TEXT("Tenue"), ClothPalette(), [this](const FLinearColor& C) { Edit.ShirtColor = C; })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f))
			[
				MakeColorRow(TEXT("Pantalon"), ClothPalette(), [this](const FLinearColor& C) { Edit.PantsColor = C; })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f))
			[
				MakeColorRow(TEXT("Couvre-chef"), ClothPalette(), [this](const FLinearColor& C) { Edit.HatColor = C; })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f))
			[
				MakeCycler(TEXT("Couvre-chef"),
					[this]() { return HatName(Edit.HatType); },
					[this](int32 Dir) { const int32 N = NumHatTypes(); Edit.HatType = (uint8)((Edit.HatType + Dir + N) % N); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f))
			[
				MakeCycler(TEXT("Accessoire"),
					[this]() { return AccessoryName(Edit.FaceAccessory); },
					[this](int32 Dir) { const int32 N = NumAccessories(); Edit.FaceAccessory = (uint8)((Edit.FaceAccessory + Dir + N) % N); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f))
			[
				MakeCycler(TEXT("Silhouette"),
					[this]() { return BodyName(Edit.BodyType); },
					[this](int32 Dir) { const int32 N = NumBodyTypes(); Edit.BodyType = (uint8)((Edit.BodyType + Dir + N) % N); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 0.f))
			[
				MakeButton(TEXT("Tenue aléatoire"), [this]()
				{
					FRandomStream Stream(FPlatformTime::Cycles());
					const FString KeepName = Edit.Name;
					const uint8 KeepGender = Edit.Gender;
					Edit = MakeRandomAppearance(Stream);
					Edit.Name = KeepName;
					if (Edit.Gender != KeepGender)
					{
						// On garde le genre choisi ; coiffure retirée au sort parmi les plus courantes
						Edit.Gender = KeepGender;
						static const uint8 HairMan[] = { 0, 1, 1, 6, 7, 2 };
						static const uint8 HairWoman[] = { 3, 4, 5, 2, 6, 3 };
						Edit.HairStyle = KeepGender == 1 ? HairWoman[Stream.RandRange(0, 5)] : HairMan[Stream.RandRange(0, 5)];
					}
					ApplyPreview();
				}, false)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				MakeButton(TEXT("Enregistrer"), [this]()
				{
					if (ULivreurGameInstance* GI = GetGI())
					{
						if (Edit.Name.TrimStartAndEnd().IsEmpty()) { Edit.Name = TEXT("Livreur"); }
						GI->SetAppearance(Edit);
						GI->SaveProfile();
						GI->StatusMessage = TEXT("Apparence enregistrée !");
					}
					ShowPage(Page_Main);
				})
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				MakeButton(TEXT("Annuler"), [this]()
				{
					if (ULivreurGameInstance* GI = GetGI()) { Edit = GI->GetAppearance(); }
					ApplyPreview();
					ShowPage(Page_Main);
				}, false)
			]
		];
}

TSharedRef<SWidget> SLivreurMainMenu::MakeHelpPage()
{
	const FString Help = TEXT(
		"LE MÉTIER\n"
		"1. Au dépôt, choisissez une commande sur le tableau (E).\n"
		"2. Portez les cartons de la zone de préparation (E) et chargez-les à l'arrière du camion (E en visant le camion).\n"
		"3. Montez côté conducteur (porte gauche) et suivez le GPS (minicarte en bas à droite, itinéraire cyan et consignes de virage).\n"
		"4. Déchargez les cartons, posez-les dans la maison ou devant, et ouvrez-les : cutter (touche 2) + clic gauche maintenu.\n"
		"5. Montez chaque meuble étape par étape. Lisez la consigne et choisissez le BON outil :\n"
		"     vis cruciformes / charnières -> Tournevis      six pans / hexagonal -> Clé Allen\n"
		"     chevilles / clous / tapoter -> Marteau           emboîter / poser / clipser -> Mains\n"
		"6. Portez le meuble monté sur son contour au sol (R pour pivoter), puis faites signer le bon de livraison au client.\n\n"
		"LES CLIENTS EXIGEANTS\n"
		"Ponctuel : respectez le délai.   Soigneux : pas de choc en camion.\n"
		"Perfectionniste : aucune erreur d'outil.   Maniaque : pas d'aimantation, placez précisément le meuble.\n"
		"Propre : ne laissez aucun emballage chez le client (rangez-les dans le camion).\n\n"
		"TRI DES EMBALLAGES\n"
		"Chaque carton ouvert laisse un tas de CARTON et un tas de PLASTIQUE. Au dépôt, jetez-les dans la bonne\n"
		"benne : bleue = carton, jaune = plastique. Bon tri : prime ; erreur de tri : amende du même montant.\n\n"
		"CLIENTS FIDÈLES\n"
		"Chaque client habite toujours à la même adresse. Satisfait, il peut repasser commande le jour même\n"
		"ou un jour suivant (liste « Prochaines commandes » sous le tableau). Les clients fidèles paient un peu plus.\n\n"
		"DIFFICULTÉ (choisie au lancement)\n"
		"Facile : pas de limite de temps, clients jamais pressés, dégâts et pénalités réduits.\n"
		"Normal : l'expérience prévue.   Difficile : délais serrés, dégâts accrus, mais meilleure paie et plus d'XP.\n\n"
		"PROGRESSION\n"
		"Chaque livraison rapporte de l'XP. En montant de niveau vous débloquez de nouveaux meubles, des commandes\n"
		"plus grandes et de nouveaux quartiers (niveaux 3, 6 et 9). Au dépôt, l'établi du mur Est (3 postes) permet\n"
		"d'acheter des améliorations : Outils (montage plus rapide), Camion (plus rapide, plus solide),\n"
		"Dépôt (bonus de paie, chargement automatique, recyclage mieux payé).\n"
		"Chaque amélioration change l'apparence des outils, du camion ou du dépôt.\n"
		"L'objet porté devient transparent pour voir où le poser. Volume musique / effets : menu pause.\n\n"
		"COMMANDES\n"
		"ZQSD/WASD déplacement, Maj courir, Espace sauter (frein à main en camion), E interagir,\n"
		"clic gauche utiliser l'outil, R ou clic droit pivoter, 1-5 / molette outils, F1 aide, Échap/P menu.\n"
		"MANETTE : stick gauche déplacement/conduite, stick droit caméra, A sauter/frein à main, X interagir,\n"
		"RT utiliser l'outil, B ou LT pivoter, L3 courir, LB/RB et croix outils, Menu pause, Vue aide.");
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))
		[
			MakeLabel(TEXT("COMMENT JOUER"), 20, true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				MakeLabel(Help, 13)
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Recommencer ma carrière à zéro"), [this]()
			{
				if (ULivreurGameInstance* GI = GetGI())
				{
					GI->ResetCareer();
					GI->StatusMessage = TEXT("Carrière remise à zéro.");
				}
			}, false)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(TEXT("Retour"), [this]() { ShowPage(Page_Main); }, false)
		];
}

// ---------------------------------------------------------------------------
// Difficulté
// ---------------------------------------------------------------------------

void SLivreurMainMenu::LaunchWithDifficulty(ELivreurDifficulty Difficulty)
{
	ULivreurGameInstance* GI = GetGI();
	if (!GI)
	{
		return;
	}
	GI->SetDifficulty(Difficulty);
	if (bLaunchAsHost)
	{
		GI->HostGame(ServerNameBox.IsValid() ? ServerNameBox->GetText().ToString() : FString(), HostMaxPlayers);
	}
	else
	{
		GI->StartSolo();
	}
}

TSharedRef<SWidget> SLivreurMainMenu::MakeDifficultyPage()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 4.f))
		[
			MakeLabel(TEXT("CHOISIR LA DIFFICULTÉ"), 20, true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))
		[
			SNew(STextBlock)
			.Font(LivreurUI::Font(13))
			.ColorAndOpacity(LivreurUI::TextSoft())
			.AutoWrapText(true)
			.Text_Lambda([this]()
			{
				const ULivreurGameInstance* GI = GetGI();
				return FText::FromString(FString::Printf(TEXT("%s — dernière difficulté utilisée : %s. Votre niveau et votre carrière sont conservés quelle que soit la difficulté."),
					bLaunchAsHost ? TEXT("Partie hébergée") : TEXT("Partie solo"),
					*LivreurProgress::DifficultyName(GI ? GI->GetDifficulty() : ELivreurDifficulty::Normal)));
			})
		];
	const ELivreurDifficulty Levels[] = { ELivreurDifficulty::Facile, ELivreurDifficulty::Normal, ELivreurDifficulty::Difficile };
	for (ELivreurDifficulty D : Levels)
	{
		Box->AddSlot().AutoHeight()
		[
			MakeButton(LivreurProgress::DifficultyName(D), [this, D]() { LaunchWithDifficulty(D); }, D == ELivreurDifficulty::Normal)
		];
		Box->AddSlot().AutoHeight().Padding(FMargin(8.f, 0.f, 0.f, 8.f))
		[
			MakeLabel(LivreurProgress::DifficultyDescription(D), 12)
		];
	}
	Box->AddSlot().AutoHeight()
	[
		MakeButton(TEXT("Retour"), [this]() { ShowPage(bLaunchAsHost ? Page_Host : Page_Main); }, false)
	];
	return Box;
}
