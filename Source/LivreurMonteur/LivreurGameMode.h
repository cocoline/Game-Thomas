#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LivreurTypes.h"
#include "LivreurGameMode.generated.h"

class ALivreurGameState;
class ALivreurCharacter;
class AClientHouse;
class ACartonActor;
class AFurnitureActor;
class ADeliveryTruck;
class APlacementMarker;
class ADepotActor;
class AOrderBoard;
class ADumpster;
class AWorkbench;
class ALivreurWorldBuilder;
class APackagingActor;

/**
 * Règles du jeu (serveur uniquement) : génération du monde, commandes,
 * déballage, montage, installation et évaluation par le client.
 *
 * Blueprints : créez BP_ModeDeJeu (Scripts/CreerBlueprints.py) pour régler les multiplicateurs,
 * remplacer les classes utilisées et réagir aux événements « BP On ... ».
 */
UCLASS()
class LIVREURMONTEUR_API ALivreurGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALivreurGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	// ---- Commandes ----
	bool AcceptContract(int32 Index, ALivreurCharacter* By);
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Meubl'Express|Partie")
	void AbandonContract(const FString& ByName);
	void TalkToClient(AClientHouse* House, ALivreurCharacter* By);

	// ---- Evénements de gameplay ----
	void UnboxCarton(ACartonActor* Carton, ALivreurCharacter* By);
	void OnAssemblyStep(AFurnitureActor* Furniture, ALivreurCharacter* By, bool bCorrect);
	void OnFurnitureDropped(AFurnitureActor* Furniture, ALivreurCharacter* By);
	void OnTruckImpact(float Damage, int32 CartonsHit);
	/** Ajoute (ou retire) de l'argent à la caisse de l'équipe avec un message. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Meubl'Express|Partie")
	void AddMoney(int32 Amount, const FString& Reason);
	/** Ramène le camion à sa place devant le dépôt. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Meubl'Express|Partie")
	void ResetTruck();

	/** Message affiché chez tous les joueurs. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Meubl'Express|Partie")
	void NotifyAll(const FString& Message, const FLinearColor& Color = FLinearColor::White);
	/** Réplique du client de la commande en cours (bulle rose). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Meubl'Express|Partie")
	void ClientSays(const FString& Line);

	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Partie")
	AClientHouse* GetActiveHouse() const;

	// ---- Progression ----
	/** Recalcule le niveau d'équipe (meilleur joueur connecté) et applique les déblocages. */
	void RecomputeTeamLevel(bool bAnnounce);
	/** Achète le palier suivant d'une amélioration (vérifie niveau et argent). By peut être vide. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Meubl'Express|Partie")
	bool BuyUpgrade(EUpgradeKind Kind, ALivreurCharacter* By);
	UFUNCTION(BlueprintPure, Category = "Meubl'Express|Partie")
	ADeliveryTruck* GetTruck() const { return Truck; }

	// ---- Réglages modifiables dans BP_ModeDeJeu ----

	/** Multiplie la paie de toutes les commandes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Meubl'Express|Réglages", meta = (ClampMin = "0.0"))
	float PayMultiplier = 1.f;
	/** Multiplie l'expérience gagnée. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Meubl'Express|Réglages", meta = (ClampMin = "0.0"))
	float XPMultiplier = 1.f;
	/** Multiplie le temps accordé pour chaque commande (le mode Facile reste sans limite). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Meubl'Express|Réglages", meta = (ClampMin = "0.1"))
	float TimeLimitMultiplier = 1.f;
	/** Argent de départ d'une nouvelle carrière. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Meubl'Express|Réglages", meta = (ClampMin = "0"))
	int32 StartingMoney = 0;

	// ---- Classes utilisées (vides = Blueprint BP_... de /Game/Blueprints s'il existe, sinon classe C++) ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<ADeliveryTruck> TruckClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<ADepotActor> DepotClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<AOrderBoard> OrderBoardClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<AWorkbench> WorkbenchClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<ADumpster> DumpsterClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<ALivreurWorldBuilder> WorldBuilderClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<AClientHouse> HouseClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<ACartonActor> CartonClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<AFurnitureActor> FurnitureClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<APackagingActor> PackagingClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Meubl'Express|Classes") TSubclassOf<APlacementMarker> MarkerClass;

	// ---- Evénements à compléter dans BP_ModeDeJeu (appelés sur le serveur, après la logique du jeu) ----

	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Contract Accepted"))
	void BP_OnContractAccepted(const FLivreurContract& Contract, ALivreurCharacter* By);
	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Carton Unboxed"))
	void BP_OnCartonUnboxed(ACartonActor* Carton, ALivreurCharacter* By);
	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Assembly Step"))
	void BP_OnAssemblyStep(AFurnitureActor* Furniture, ALivreurCharacter* By, bool bCorrectTool);
	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Contract Completed"))
	void BP_OnContractCompleted(const FLivreurSummary& Summary);
	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Money Changed"))
	void BP_OnMoneyChanged(int32 Delta, int32 NewTotal, const FString& Reason);
	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Upgrade Bought"))
	void BP_OnUpgradeBought(EUpgradeKind Kind, int32 NewTier);
	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Team Level Up"))
	void BP_OnTeamLevelUp(int32 NewLevel);
	UFUNCTION(BlueprintImplementableEvent, Category = "Meubl'Express|Evénements", meta = (DisplayName = "BP On Truck Impact"))
	void BP_OnTruckImpact(float Damage, int32 CartonsHit);

protected:
	void SpawnWorld();
	void UnlockDistricts(int32 NewCount, bool bAnnounce);
	void AnnounceUnlocks(int32 FromLevel, int32 ToLevel);
	void AwardExperience(int32 Amount);
	void RefillContracts();
	/** ForcedClient : client imposé (commande promise d'un client fidèle), sinon tirage au hasard. */
	FLivreurContract GenerateContract(int32 ForcedClient = INDEX_NONE);
	/** Maison attitrée du client (attribuée à sa première commande). */
	int32 PickHouseForClient(int32 ClientIndex);
	void CompleteContract(AClientHouse* House);
	void ClearContractActors(int32 ContractId, bool bKeepDelivered);
	void ClearHouse(AClientHouse* House);
	void LoadCareer();
	void SaveCareer();
	TArray<APlacementMarker*> GetMarkers(int32 ContractId) const;
	AFurnitureActor* FindFurniture(int32 ContractId, int32 ItemIndex) const;

	ALivreurGameState* GetLivreurGameState() const;

	UPROPERTY() TArray<TObjectPtr<AClientHouse>> Houses;
	UPROPERTY() TObjectPtr<ADeliveryTruck> Truck;

	/** Client -> maison attitrée, et nombre de commandes déjà livrées par client. */
	TMap<int32, int32> ClientHomes;
	TMap<int32, int32> ClientOrders;

	int32 ContractCounter = 0;
	int32 SpawnCounter = 0;
	int32 SummarySerial = 0;
	bool bWarnedHalf = false;
	bool bWarnedLate = false;
	float ComplaintCooldown = 0.f;
};
