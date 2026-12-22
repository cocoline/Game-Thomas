#include "LivreurGameInstance.h"
#include "LivreurMonteur.h"
#include "LivreurSaveGame.h"
#include "LivreurData.h"
#include "LivreurAudio.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Kismet/GameplayStatics.h"
#include "GameMapsSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "LivreurBlueprints.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"

namespace
{
	const TCHAR* ProfileSlot = TEXT("LivreurProfil");
	const TCHAR* MenuModeOption = TEXT("game=/Script/LivreurMonteur.LivreurMenuGameMode");
	const FName ServerNameKey(TEXT("LIVREUR_SERVER_NAME"));
	const FName HostNameKey(TEXT("LIVREUR_HOST_NAME"));
}

void ULivreurGameInstance::Init()
{
	Super::Init();
	ULivreurSaveGame* S = GetOrCreateSave();
	if (S->bHasAppearance)
	{
		Appearance = S->Appearance;
	}
	else
	{
		FRandomStream Stream(FPlatformTime::Cycles());
		Appearance = LivreurData::MakeRandomAppearance(Stream);
		Appearance.HatType = 1;
		Appearance.ShirtColor = LivreurData::SRGB(230, 110, 20);
		Appearance.Name = FString::Printf(TEXT("Livreur%03d"), Stream.RandRange(1, 999));
	}
	LivreurAudio::SetVolumes(S->MusicVolume, S->SfxVolume);

	// Premier lancement du jeu (hors éditeur) : test rapide du PC et choix automatique de la qualité graphique
	// adaptée. Le joueur peut ensuite la changer dans le menu pause.
	if (!GIsEditor && !IsRunningDedicatedServer() && GEngine)
	{
		if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
		{
			if (Settings->GetLastCPUBenchmarkResult() < 0.f)
			{
				Settings->RunHardwareBenchmark();
				Settings->ApplyHardwareBenchmarkResults();
				Settings->SaveSettings();
			}
		}
	}
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &ULivreurGameInstance::HandleNetworkFailure);
		GEngine->OnTravelFailure().AddUObject(this, &ULivreurGameInstance::HandleTravelFailure);
	}
}

void ULivreurGameInstance::Shutdown()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().RemoveAll(this);
		GEngine->OnTravelFailure().RemoveAll(this);
	}
	Super::Shutdown();
}

// ---------------------------------------------------------------------------
// Sauvegarde
// ---------------------------------------------------------------------------

ULivreurSaveGame* ULivreurGameInstance::GetOrCreateSave()
{
	if (!Save)
	{
		if (UGameplayStatics::DoesSaveGameExist(ProfileSlot, 0))
		{
			Save = Cast<ULivreurSaveGame>(UGameplayStatics::LoadGameFromSlot(ProfileSlot, 0));
		}
		if (!Save)
		{
			Save = Cast<ULivreurSaveGame>(UGameplayStatics::CreateSaveGameObject(ULivreurSaveGame::StaticClass()));
		}
	}
	return Save;
}

void ULivreurGameInstance::SaveProfile()
{
	ULivreurSaveGame* S = GetOrCreateSave();
	S->Appearance = Appearance;
	S->bHasAppearance = true;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
}

void ULivreurGameInstance::LoadCareer(int32& OutMoney, float& OutReputation, int32& OutCompleted) const
{
	const ULivreurSaveGame* S = const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave();
	OutMoney = S->Money;
	OutReputation = S->Reputation;
	OutCompleted = S->CompletedContracts;
}

void ULivreurGameInstance::SaveCareer(int32 Money, float Reputation, int32 Completed)
{
	ULivreurSaveGame* S = GetOrCreateSave();
	S->Money = Money;
	S->Reputation = Reputation;
	S->CompletedContracts = Completed;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
}

void ULivreurGameInstance::ResetCareer()
{
	SaveUpgrades(TArray<int32>());
	SaveClientHistory(TMap<int32, int32>(), TMap<int32, int32>(), TArray<FLivreurPlannedOrder>());
	SaveCareer(0, 3.f, 0);
}

int32 ULivreurGameInstance::GetPlayerLevel() const
{
	return FMath::Clamp(const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave()->PlayerLevel, 1, LivreurProgress::MaxLevel());
}

int32 ULivreurGameInstance::GetPlayerXP() const
{
	return FMath::Max(0, const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave()->PlayerXP);
}

void ULivreurGameInstance::SetPlayerProgress(int32 Level, int32 XP)
{
	ULivreurSaveGame* S = GetOrCreateSave();
	S->PlayerLevel = Level;
	S->PlayerXP = XP;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
}

TArray<int32> ULivreurGameInstance::LoadUpgrades() const
{
	TArray<int32> Out = const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave()->Upgrades;
	Out.SetNum((int32)EUpgradeKind::Count);
	for (int32& V : Out)
	{
		V = FMath::Clamp(V, 0, LivreurProgress::NumTiers());
	}
	return Out;
}

void ULivreurGameInstance::SaveUpgrades(const TArray<int32>& Upgrades)
{
	ULivreurSaveGame* S = GetOrCreateSave();
	S->Upgrades = Upgrades;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
}

void ULivreurGameInstance::LoadClientHistory(TMap<int32, int32>& OutHomes, TMap<int32, int32>& OutOrders, TArray<FLivreurPlannedOrder>& OutPlanned) const
{
	const ULivreurSaveGame* S = const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave();
	OutHomes = S->ClientHomes;
	OutOrders = S->ClientOrders;
	OutPlanned = S->PlannedOrders;
}

void ULivreurGameInstance::SaveClientHistory(const TMap<int32, int32>& Homes, const TMap<int32, int32>& Orders, const TArray<FLivreurPlannedOrder>& Planned)
{
	ULivreurSaveGame* S = GetOrCreateSave();
	S->ClientHomes = Homes;
	S->ClientOrders = Orders;
	S->PlannedOrders = Planned;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
}

ELivreurDifficulty ULivreurGameInstance::GetDifficulty() const
{
	return (ELivreurDifficulty)FMath::Clamp((int32)const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave()->Difficulty, 0, 2);
}

void ULivreurGameInstance::SetDifficulty(ELivreurDifficulty Difficulty)
{
	ULivreurSaveGame* S = GetOrCreateSave();
	S->Difficulty = (uint8)Difficulty;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
}

float ULivreurGameInstance::GetMusicVolume() const
{
	return const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave()->MusicVolume;
}

float ULivreurGameInstance::GetSfxVolume() const
{
	return const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave()->SfxVolume;
}

void ULivreurGameInstance::SetVolumes(float Music, float Sfx)
{
	ULivreurSaveGame* S = GetOrCreateSave();
	S->MusicVolume = FMath::Clamp(Music, 0.f, 1.f);
	S->SfxVolume = FMath::Clamp(Sfx, 0.f, 1.f);
	LivreurAudio::SetVolumes(S->MusicVolume, S->SfxVolume);
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
}

FString ULivreurGameInstance::GetLastServerName() const
{
	const ULivreurSaveGame* S = const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave();
	return S->LastServerName.IsEmpty() ? FString::Printf(TEXT("Partie de %s"), *Appearance.Name) : S->LastServerName;
}

FString ULivreurGameInstance::GetLastJoinAddress() const
{
	const ULivreurSaveGame* S = const_cast<ULivreurGameInstance*>(this)->GetOrCreateSave();
	return S->LastJoinAddress.IsEmpty() ? FString(TEXT("127.0.0.1")) : S->LastJoinAddress;
}

// ---------------------------------------------------------------------------
// Navigation
// ---------------------------------------------------------------------------

FString ULivreurGameInstance::GetGameMapPath() const
{
	return UGameMapsSettings::GetGameDefaultMap();
}

IOnlineSessionPtr ULivreurGameInstance::GetSessionInterface() const
{
	IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
	if (OSS)
	{
		return OSS->GetSessionInterface();
	}
	return IOnlineSessionPtr();
}

void ULivreurGameInstance::StartSolo()
{
	LastError.Empty();
	DestroySessionIfAny();
	UGameplayStatics::OpenLevel(GetWorld(), FName(*GetGameMapPath()), true, LivreurBlueprints::GameModeOption());
}

void ULivreurGameInstance::TravelToHostedMap()
{
	StatusMessage = TEXT("Chargement de la partie...");
	UGameplayStatics::OpenLevel(GetWorld(), FName(*GetGameMapPath()), true, FString(TEXT("listen?")) + LivreurBlueprints::GameModeOption());
}

void ULivreurGameInstance::HostGame(const FString& ServerName, int32 MaxPlayers)
{
	LastError.Empty();
	PendingServerName = ServerName.IsEmpty() ? GetLastServerName() : ServerName;
	PendingMaxPlayers = FMath::Clamp(MaxPlayers, 2, 4);
	ULivreurSaveGame* S = GetOrCreateSave();
	S->LastServerName = PendingServerName;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);

	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid())
	{
		// Pas de sous-système en ligne : on héberge quand même, connexion par IP uniquement.
		TravelToHostedMap();
		return;
	}
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		bPendingHost = true;
		DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(this, &ULivreurGameInstance::OnDestroySessionComplete));
		Sessions->DestroySession(NAME_GameSession);
		return;
	}
	CreateHostSession();
}

void ULivreurGameInstance::CreateHostSession()
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid())
	{
		TravelToHostedMap();
		return;
	}
	IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
	const bool bLan = !OSS || OSS->GetSubsystemName() == FName(TEXT("NULL"));

	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = bLan;
	Settings.NumPublicConnections = PendingMaxPlayers;
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bUsesPresence = true;
	Settings.bAllowJoinViaPresence = true;
	Settings.bUseLobbiesIfAvailable = true;
	Settings.Set(ServerNameKey, PendingServerName, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	Settings.Set(HostNameKey, Appearance.Name, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	StatusMessage = TEXT("Création de la partie...");
	CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &ULivreurGameInstance::OnCreateSessionComplete));
	if (!Sessions->CreateSession(0, NAME_GameSession, Settings))
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		UE_LOG(LogLivreur, Warning, TEXT("CreateSession a échoué, hébergement sans session (connexion par IP)."));
		TravelToHostedMap();
	}
}

void ULivreurGameInstance::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
	}
	if (!bWasSuccessful)
	{
		UE_LOG(LogLivreur, Warning, TEXT("Session non créée, hébergement sans annonce LAN."));
	}
	TravelToHostedMap();
}

void ULivreurGameInstance::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	}
	if (bPendingHost)
	{
		bPendingHost = false;
		CreateHostSession();
	}
}

void ULivreurGameInstance::DestroySessionIfAny()
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (Sessions.IsValid() && Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}
}

void ULivreurGameInstance::FindLanGames()
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid())
	{
		LastError = TEXT("Recherche impossible : aucun sous-système en ligne actif. Utilisez la connexion par IP.");
		return;
	}
	if (bSearching)
	{
		return;
	}
	IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->bIsLanQuery = !OSS || OSS->GetSubsystemName() == FName(TEXT("NULL"));
	SessionSearch->MaxSearchResults = 50;
	if (!SessionSearch->bIsLanQuery)
	{
		SessionSearch->QuerySettings.Set(FName(TEXT("PRESENCESEARCH")), true, EOnlineComparisonOp::Equals);
		SessionSearch->QuerySettings.Set(FName(TEXT("LOBBYSEARCH")), true, EOnlineComparisonOp::Equals);
	}

	bSearching = true;
	LastError.Empty();
	StatusMessage = TEXT("Recherche des parties...");
	FindHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &ULivreurGameInstance::OnFindSessionsComplete));
	if (!Sessions->FindSessions(0, SessionSearch.ToSharedRef()))
	{
		OnFindSessionsComplete(false);
	}
}

void ULivreurGameInstance::OnFindSessionsComplete(bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessionInterface())
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
	}
	bSearching = false;
	SearchResults.Reset();
	if (bWasSuccessful && SessionSearch.IsValid())
	{
		for (int32 i = 0; i < SessionSearch->SearchResults.Num(); ++i)
		{
			const FOnlineSessionSearchResult& R = SessionSearch->SearchResults[i];
			FLivreurServerEntry E;
			E.SearchIndex = i;
			R.Session.SessionSettings.Get(ServerNameKey, E.ServerName);
			R.Session.SessionSettings.Get(HostNameKey, E.HostName);
			if (E.ServerName.IsEmpty()) { E.ServerName = R.Session.OwningUserName; }
			E.MaxPlayers = R.Session.SessionSettings.NumPublicConnections;
			E.Players = E.MaxPlayers - R.Session.NumOpenPublicConnections;
			E.Ping = R.PingInMs;
			SearchResults.Add(E);
		}
	}
	StatusMessage = SearchResults.Num() > 0 ? FString::Printf(TEXT("%d partie(s) trouvée(s)."), SearchResults.Num())
		: FString(TEXT("Aucune partie trouvée en LAN. Essayez la connexion par IP."));
	++SearchSerial;
}

void ULivreurGameInstance::JoinSearchResult(int32 Index)
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (!Sessions.IsValid() || !SessionSearch.IsValid() || !SessionSearch->SearchResults.IsValidIndex(Index))
	{
		return;
	}
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}
	StatusMessage = TEXT("Connexion à la partie...");
	JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &ULivreurGameInstance::OnJoinSessionComplete));
	Sessions->JoinSession(0, NAME_GameSession, SessionSearch->SearchResults[Index]);
}

void ULivreurGameInstance::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSessionPtr Sessions = GetSessionInterface();
	if (Sessions.IsValid())
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	}
	FString Url;
	if (Result != EOnJoinSessionCompleteResult::Success || !Sessions.IsValid() || !Sessions->GetResolvedConnectString(SessionName, Url))
	{
		LastError = TEXT("Impossible de rejoindre cette partie (pleine ou introuvable).");
		StatusMessage.Empty();
		return;
	}
	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		PC->ClientTravel(Url, TRAVEL_Absolute);
	}
}

void ULivreurGameInstance::JoinByAddress(const FString& Address)
{
	FString Addr = Address.TrimStartAndEnd();
	if (Addr.IsEmpty())
	{
		LastError = TEXT("Entrez l'adresse IP de l'hôte (ex. 192.168.1.20).");
		return;
	}
	ULivreurSaveGame* S = GetOrCreateSave();
	S->LastJoinAddress = Addr;
	UGameplayStatics::SaveGameToSlot(S, ProfileSlot, 0);
	if (!Addr.Contains(TEXT(":")))
	{
		Addr += TEXT(":7777");
	}
	LastError.Empty();
	StatusMessage = FString::Printf(TEXT("Connexion à %s..."), *Addr);
	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		PC->ClientTravel(Addr, TRAVEL_Absolute);
	}
}

void ULivreurGameInstance::ReturnToMainMenu()
{
	DestroySessionIfAny();
	StatusMessage.Empty();
	UGameplayStatics::OpenLevel(GetWorld(), FName(*GetGameMapPath()), true, MenuModeOption);
}

void ULivreurGameInstance::QuitGame()
{
	DestroySessionIfAny();
	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		PC->ConsoleCommand(TEXT("quit"));
	}
}

void ULivreurGameInstance::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	LastError = FString::Printf(TEXT("Connexion perdue : %s"), *ErrorString);
	StatusMessage.Empty();
	DestroySessionIfAny();
}

void ULivreurGameInstance::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString)
{
	LastError = FString::Printf(TEXT("Impossible de rejoindre la partie : %s"), *ErrorString);
	StatusMessage.Empty();
}
