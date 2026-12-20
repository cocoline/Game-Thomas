#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/EngineBaseTypes.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "LivreurTypes.h"
#include "LivreurGameInstance.generated.h"

class FOnlineSessionSearch;
class UNetDriver;
class UWorld;
class ULivreurSaveGame;

struct FLivreurServerEntry
{
	FString ServerName;
	FString HostName;
	int32 Players = 0;
	int32 MaxPlayers = 0;
	int32 Ping = 0;
	int32 SearchIndex = 0;
};

/**
 * Persiste entre les niveaux : profil du joueur, sauvegarde, sessions multijoueur.
 * Multijoueur : un joueur héberge (listen server), les autres le rejoignent
 * via la recherche LAN (Online Subsystem Null / Steam) ou directement par adresse IP.
 */
UCLASS()
class LIVREURMONTEUR_API ULivreurGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	// ---- Profil ----
	const FLivreurAppearance& GetAppearance() const { return Appearance; }
	void SetAppearance(const FLivreurAppearance& InAppearance) { Appearance = InAppearance; }
	void SaveProfile();

	void LoadCareer(int32& OutMoney, float& OutReputation, int32& OutCompleted) const;
	void SaveCareer(int32 Money, float Reputation, int32 Completed);
	void ResetCareer();

	// Progression du personnage
	int32 GetPlayerLevel() const;
	int32 GetPlayerXP() const;
	void SetPlayerProgress(int32 Level, int32 XP);

	// Améliorations de l'entreprise (hôte)
	TArray<int32> LoadUpgrades() const;
	void SaveUpgrades(const TArray<int32>& Upgrades);

	/** Historique des clients de l'hôte (adresses, nombre de commandes, commandes promises). */
	void LoadClientHistory(TMap<int32, int32>& OutHomes, TMap<int32, int32>& OutOrders, TArray<FLivreurPlannedOrder>& OutPlanned) const;
	void SaveClientHistory(const TMap<int32, int32>& Homes, const TMap<int32, int32>& Orders, const TArray<FLivreurPlannedOrder>& Planned);

	// Réglages
	ELivreurDifficulty GetDifficulty() const;
	void SetDifficulty(ELivreurDifficulty Difficulty);
	float GetMusicVolume() const;
	float GetSfxVolume() const;
	void SetVolumes(float Music, float Sfx);

	FString GetLastServerName() const;
	FString GetLastJoinAddress() const;

	// ---- Parties ----
	void StartSolo();
	void HostGame(const FString& ServerName, int32 MaxPlayers);
	void FindLanGames();
	void JoinSearchResult(int32 Index);
	void JoinByAddress(const FString& Address);
	void ReturnToMainMenu();
	void QuitGame();
	void DestroySessionIfAny();

	bool IsSearching() const { return bSearching; }
	int32 GetSearchSerial() const { return SearchSerial; }
	const TArray<FLivreurServerEntry>& GetSearchResults() const { return SearchResults; }

	FString StatusMessage;
	FString LastError;

protected:
	FString GetGameMapPath() const;
	IOnlineSessionPtr GetSessionInterface() const;
	void CreateHostSession();
	void TravelToHostedMap();

	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnFindSessionsComplete(bool bWasSuccessful);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);

	ULivreurSaveGame* GetOrCreateSave();

	UPROPERTY() TObjectPtr<ULivreurSaveGame> Save;

	FLivreurAppearance Appearance;
	TSharedPtr<FOnlineSessionSearch> SessionSearch;
	TArray<FLivreurServerEntry> SearchResults;
	int32 SearchSerial = 0;
	bool bSearching = false;
	bool bPendingHost = false;
	FString PendingServerName;
	int32 PendingMaxPlayers = 4;

	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
	FDelegateHandle DestroyHandle;
};
