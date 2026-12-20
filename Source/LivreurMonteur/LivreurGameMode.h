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

/**
 * Règles du jeu (serveur uniquement) : génération du monde, commandes,
 * déballage, montage, installation et évaluation par le client.
 */
UCLASS()
class LIVREURMONTEUR_API ALivreurGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALivreurGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	// ---- Commandes ----
	bool AcceptContract(int32 Index, ALivreurCharacter* By);
	void AbandonContract(const FString& ByName);
	void TalkToClient(AClientHouse* House, ALivreurCharacter* By);

	// ---- Evénements de gameplay ----
	void UnboxCarton(ACartonActor* Carton, ALivreurCharacter* By);
	void OnAssemblyStep(AFurnitureActor* Furniture, ALivreurCharacter* By, bool bCorrect);
	void OnFurnitureDropped(AFurnitureActor* Furniture, ALivreurCharacter* By);
	void OnTruckImpact(float Damage, int32 CartonsHit);
	void AddMoney(int32 Amount, const FString& Reason);
	void ResetTruck();

	void NotifyAll(const FString& Message, const FLinearColor& Color = FLinearColor::White);
	void ClientSays(const FString& Line);

	AClientHouse* GetActiveHouse() const;

	// ---- Progression ----
	/** Recalcule le niveau d'équipe (meilleur joueur connecté) et applique les déblocages. */
	void RecomputeTeamLevel(bool bAnnounce);
	bool BuyUpgrade(EUpgradeKind Kind, ALivreurCharacter* By);
	ADeliveryTruck* GetTruck() const { return Truck; }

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
