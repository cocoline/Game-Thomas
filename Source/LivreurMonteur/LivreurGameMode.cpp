#include "LivreurGameMode.h"
#include "LivreurMonteur.h"
#include "LivreurGameState.h"
#include "LivreurPlayerState.h"
#include "LivreurPlayerController.h"
#include "LivreurCharacter.h"
#include "LivreurHUD.h"
#include "LivreurGameInstance.h"
#include "LivreurData.h"
#include "LivreurStatics.h"
#include "LivreurWorldBuilder.h"
#include "DepotActor.h"
#include "OrderBoard.h"
#include "Dumpster.h"
#include "ClientHouse.h"
#include "DeliveryTruck.h"
#include "CartonActor.h"
#include "FurnitureActor.h"
#include "PackagingActor.h"
#include "PlacementMarker.h"
#include "Workbench.h"
#include "LivreurAudio.h"
#include "LivreurBlueprints.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor ColInfo(0.85f, 0.9f, 1.f);
	const FLinearColor ColGood(0.35f, 1.f, 0.45f);
	const FLinearColor ColWarn(1.f, 0.65f, 0.15f);
	const FLinearColor ColBad(1.f, 0.3f, 0.25f);
	const FLinearColor ColClient(1.f, 0.55f, 0.85f);
}

ALivreurGameMode::ALivreurGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;
	DefaultPawnClass = ALivreurCharacter::StaticClass();
	PlayerControllerClass = ALivreurPlayerController::StaticClass();
	PlayerStateClass = ALivreurPlayerState::StaticClass();
	GameStateClass = ALivreurGameState::StaticClass();
	HUDClass = ALivreurHUD::StaticClass();
	bUseSeamlessTravel = false;
}

void ALivreurGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	// Blueprints : chaque classe C++ est remplacée par son Blueprint de /Game/Blueprints s'il existe
	// (sauf si BP_ModeDeJeu a déjà choisi une autre classe).
	auto Pick = [](UClass* Current, UClass* Native, const TCHAR* Name) -> UClass*
	{
		return (!Current || Current == Native) ? LivreurBlueprints::Resolve(Native, Name) : Current;
	};
	DefaultPawnClass = Pick(DefaultPawnClass, ALivreurCharacter::StaticClass(), TEXT("BP_Personnage"));
	PlayerControllerClass = Pick(PlayerControllerClass, ALivreurPlayerController::StaticClass(), TEXT("BP_ControleurJoueur"));
	PlayerStateClass = Pick(PlayerStateClass, ALivreurPlayerState::StaticClass(), TEXT("BP_EtatJoueur"));
	GameStateClass = Pick(GameStateClass, ALivreurGameState::StaticClass(), TEXT("BP_EtatPartie"));
	HUDClass = Pick(HUDClass, ALivreurHUD::StaticClass(), TEXT("BP_HUD"));
	TruckClass = Pick(TruckClass, ADeliveryTruck::StaticClass(), TEXT("BP_Camion"));
	DepotClass = Pick(DepotClass, ADepotActor::StaticClass(), TEXT("BP_Depot"));
	OrderBoardClass = Pick(OrderBoardClass, AOrderBoard::StaticClass(), TEXT("BP_TableauCommandes"));
	WorkbenchClass = Pick(WorkbenchClass, AWorkbench::StaticClass(), TEXT("BP_Etabli"));
	DumpsterClass = Pick(DumpsterClass, ADumpster::StaticClass(), TEXT("BP_BenneTri"));
	WorldBuilderClass = Pick(WorldBuilderClass, ALivreurWorldBuilder::StaticClass(), TEXT("BP_Ville"));
	HouseClass = Pick(HouseClass, AClientHouse::StaticClass(), TEXT("BP_MaisonClient"));
	CartonClass = Pick(CartonClass, ACartonActor::StaticClass(), TEXT("BP_Carton"));
	FurnitureClass = Pick(FurnitureClass, AFurnitureActor::StaticClass(), TEXT("BP_Meuble"));
	PackagingClass = Pick(PackagingClass, APackagingActor::StaticClass(), TEXT("BP_Emballages"));
	MarkerClass = Pick(MarkerClass, APlacementMarker::StaticClass(), TEXT("BP_Emplacement"));
	Super::InitGame(MapName, Options, ErrorMessage);
}

ALivreurGameState* ALivreurGameMode::GetLivreurGameState() const
{
	return GetGameState<ALivreurGameState>();
}

void ALivreurGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (ALivreurGameState* GS = GetLivreurGameState())
	{
		if (const ULivreurGameInstance* GI = GetGameInstance<ULivreurGameInstance>())
		{
			GS->Difficulty = GI->GetDifficulty();
		}
	}
	SpawnWorld();
	LoadCareer();
	RefillContracts();
}

void ALivreurGameMode::SpawnWorld()
{
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<ALivreurWorldBuilder>(*WorldBuilderClass, FTransform::Identity, Params);
	World->SpawnActor<ADepotActor>(*DepotClass, FTransform(LivreurLayout::DepotCenter()), Params);
	World->SpawnActor<AOrderBoard>(*OrderBoardClass, LivreurLayout::BoardTransform(), Params);
	// Bennes de tri : carton et plastique
	for (EPackagingKind Kind : { EPackagingKind::Carton, EPackagingKind::Plastique })
	{
		const FTransform BinT = LivreurLayout::DumpsterTransform(Kind);
		if (ADumpster* Bin = World->SpawnActorDeferred<ADumpster>(*DumpsterClass, BinT, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Bin->InitBin(Kind);
			Bin->FinishSpawning(BinT);
		}
	}

	// Etabli d'amélioration (outils, camion, dépôt)
	World->SpawnActor<AWorkbench>(*WorkbenchClass, LivreurLayout::WorkbenchTransform(), Params);

	// Maisons : seules celles des quartiers débloqués existent (la ville s'agrandit avec le niveau).
	Houses.SetNum(LivreurData::GetHouses().Num());
	UnlockDistricts(1, false);

	Truck = World->SpawnActor<ADeliveryTruck>(*TruckClass, LivreurLayout::TruckParking(), Params);
}

void ALivreurGameMode::UnlockDistricts(int32 NewCount, bool bAnnounce)
{
	ALivreurGameState* GS = GetLivreurGameState();
	UWorld* World = GetWorld();
	const TArray<FHouseDef>& Defs = LivreurData::GetHouses();
	NewCount = FMath::Clamp(NewCount, 1, LivreurProgress::NumDistricts());
	for (int32 i = 0; i < Defs.Num(); ++i)
	{
		if (Defs[i].District >= NewCount || !Houses.IsValidIndex(i) || Houses[i])
		{
			continue;
		}
		const FTransform T(FRotator(0.f, Defs[i].Yaw, 0.f), Defs[i].Location);
		AClientHouse* House = World->SpawnActorDeferred<AClientHouse>(*HouseClass, T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (House)
		{
			House->InitHouse(i);
			House->FinishSpawning(T);
			Houses[i] = House;
		}
	}
	if (GS && NewCount > GS->UnlockedDistricts)
	{
		const int32 Old = GS->UnlockedDistricts;
		GS->UnlockedDistricts = NewCount;
		GS->ForceNetUpdate();
		if (bAnnounce)
		{
			for (int32 D = Old; D < NewCount; ++D)
			{
				NotifyAll(FString::Printf(TEXT("La ville s'agrandit : nouveau quartier « %s » ! De nouveaux clients vous attendent."),
					*LivreurProgress::DistrictName(D)), ColGood);
			}
		}
	}
}

void ALivreurGameMode::RecomputeTeamLevel(bool bAnnounce)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS)
	{
		return;
	}
	int32 Best = 1;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (const ALivreurPlayerState* LPS = Cast<ALivreurPlayerState>(PS))
		{
			Best = FMath::Max(Best, LPS->Level);
		}
	}
	// Le niveau d'équipe ne redescend pas pendant la partie (si le meilleur joueur s'en va).
	const int32 Old = GS->TeamLevel;
	if (Best > Old)
	{
		GS->TeamLevel = Best;
		BP_OnTeamLevelUp(Best);
		// Les commandes proposées suivent le nouveau niveau (meubles, taille des commandes)
		GS->Available.Reset();
		RefillContracts();
		GS->ForceNetUpdate();
		if (bAnnounce)
		{
			AnnounceUnlocks(Old, Best);
		}
		else if (Old > 1 || Best > 1)
		{
			NotifyAll(FString::Printf(TEXT("Niveau d'équipe : %d (catalogue, quartiers et améliorations débloqués en conséquence)."), Best), ColInfo);
		}
	}
	UnlockDistricts(LivreurProgress::DistrictsForLevel(GS->TeamLevel), bAnnounce);
}

void ALivreurGameMode::AnnounceUnlocks(int32 FromLevel, int32 ToLevel)
{
	NotifyAll(FString::Printf(TEXT("L'équipe passe au niveau %d !"), ToLevel), ColGood);
	TArray<FString> NewFurniture;
	for (const FFurnitureDef& F : LivreurData::GetFurniture())
	{
		if (F.RequiredLevel > FromLevel && F.RequiredLevel <= ToLevel)
		{
			NewFurniture.Add(F.Name);
		}
	}
	if (NewFurniture.Num() > 0)
	{
		NotifyAll(FString::Printf(TEXT("Nouveau au catalogue : %s"), *FString::Join(NewFurniture, TEXT(", "))), ColInfo);
	}
	for (int32 K = 0; K < (int32)EUpgradeKind::Count; ++K)
	{
		for (int32 Tier = 1; Tier <= LivreurProgress::NumTiers(); ++Tier)
		{
			const int32 Req = LivreurProgress::TierRequiredLevel((EUpgradeKind)K, Tier);
			if (Req > FromLevel && Req <= ToLevel)
			{
				NotifyAll(FString::Printf(TEXT("Amélioration disponible au dépôt : %s niveau %d"), *LivreurProgress::UpgradeName((EUpgradeKind)K), Tier), ColInfo);
			}
		}
	}
	if (LivreurProgress::MaxItemsForLevel(ToLevel) > LivreurProgress::MaxItemsForLevel(FromLevel))
	{
		NotifyAll(FString::Printf(TEXT("Les clients commandent désormais jusqu'à %d meubles à la fois."), LivreurProgress::MaxItemsForLevel(ToLevel)), ColInfo);
	}
}

void ALivreurGameMode::AwardExperience(int32 Amount)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS || Amount <= 0)
	{
		return;
	}
	for (APlayerState* PS : GS->PlayerArray)
	{
		ALivreurPlayerState* LPS = Cast<ALivreurPlayerState>(PS);
		if (!LPS)
		{
			continue;
		}
		const int32 Gained = LPS->AddXP(Amount);
		if (ALivreurPlayerController* PC = Cast<ALivreurPlayerController>(LPS->GetOwner()))
		{
			PC->ClientProgress(LPS->Level, LPS->XP, Gained, Amount);
		}
	}
	RecomputeTeamLevel(true);
}

bool ALivreurGameMode::BuyUpgrade(EUpgradeKind Kind, ALivreurCharacter* By)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS)
	{
		return false;
	}
	const int32 K = (int32)Kind;
	GS->Upgrades.SetNum((int32)EUpgradeKind::Count);
	const int32 Next = GS->Upgrades[K] + 1;
	if (Next > LivreurProgress::NumTiers())
	{
		if (By) { By->NotifyOwner(TEXT("Cette amélioration est déjà au maximum."), ColInfo); }
		return false;
	}
	const int32 Req = LivreurProgress::TierRequiredLevel(Kind, Next);
	const int32 Cost = LivreurProgress::TierCost(Kind, Next);
	if (GS->TeamLevel < Req)
	{
		if (By) { By->NotifyOwner(FString::Printf(TEXT("Niveau d'équipe %d requis pour cette amélioration."), Req), ColWarn); }
		return false;
	}
	if (GS->Money < Cost)
	{
		if (By) { By->NotifyOwner(FString::Printf(TEXT("Il manque %s dans la caisse."), *LivreurStatics::FormatMoney(Cost - GS->Money)), ColWarn); }
		return false;
	}
	GS->Money -= Cost;
	BP_OnMoneyChanged(-Cost, GS->Money, FString::Printf(TEXT("Amélioration %s"), *LivreurProgress::UpgradeName(Kind)));
	GS->Upgrades[K] = Next;
	GS->ForceNetUpdate();
	LivreurAudio::PlayAll(this, ELivreurSound::Upgrade, FVector::ZeroVector, true);
	NotifyAll(FString::Printf(TEXT("Amélioration achetée par %s : %s niveau %d — %s"),
		By ? *By->GetDisplayName() : TEXT("l'équipe"), *LivreurProgress::UpgradeName(Kind), Next, *LivreurProgress::TierDescription(Kind, Next)), ColGood);
	SaveCareer();
	BP_OnUpgradeBought(Kind, Next);
	return true;
}

void ALivreurGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer || NewPlayer->IsPendingKillPending())
	{
		return;
	}
	RestartPlayerAtTransform(NewPlayer, LivreurLayout::PlayerSpawn(SpawnCounter++));
}

void ALivreurGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if (GetNetMode() != NM_Standalone && GetNumPlayers() > 1)
	{
		NotifyAll(TEXT("Un nouveau collègue rejoint l'équipe !"), ColGood);
	}
	RecomputeTeamLevel(false);
}

void ALivreurGameMode::Logout(AController* Exiting)
{
	if (const APlayerState* PS = Exiting ? Exiting->GetPlayerState<APlayerState>() : nullptr)
	{
		NotifyAll(FString::Printf(TEXT("%s a quitté la partie."), *PS->GetPlayerName()), ColWarn);
	}
	Super::Logout(Exiting);
}

// ---------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------

void ALivreurGameMode::NotifyAll(const FString& Message, const FLinearColor& Color)
{
	if (ALivreurGameState* GS = GetLivreurGameState())
	{
		GS->MulticastNotify(Message, Color);
	}
}

void ALivreurGameMode::ClientSays(const FString& Line)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS || !GS->Active.IsValid())
	{
		return;
	}
	if (const FClientDef* Client = LivreurData::GetClient(GS->Active.ClientIndex))
	{
		NotifyAll(FString::Printf(TEXT("%s : « %s »"), *Client->Name, *Line), ColClient);
	}
}

void ALivreurGameMode::AddMoney(int32 Amount, const FString& Reason)
{
	if (ALivreurGameState* GS = GetLivreurGameState())
	{
		GS->Money += Amount;
		NotifyAll(FString::Printf(TEXT("%s : %s%d €"), *Reason, Amount >= 0 ? TEXT("+") : TEXT(""), Amount), ColGood);
		SaveCareer();
		BP_OnMoneyChanged(Amount, GS->Money, Reason);
	}
}

// ---------------------------------------------------------------------------
// Commandes
// ---------------------------------------------------------------------------

FLivreurContract ALivreurGameMode::GenerateContract(int32 ForcedClient)
{
	ALivreurGameState* GS = GetLivreurGameState();
	const TArray<FClientDef>& Clients = LivreurData::GetClients();
	const TArray<FHouseDef>& HouseDefs = LivreurData::GetHouses();
	const int32 TeamLevel = GS ? GS->TeamLevel : 1;
	const ELivreurDifficulty Difficulty = GS ? GS->Difficulty : ELivreurDifficulty::Normal;

	// Les clients très exigeants n'apparaissent qu'avec le niveau
	const int32 MaxDemands = LivreurProgress::MaxDemandsForLevel(TeamLevel, Difficulty);
	int32 ClientIndex = Clients.IsValidIndex(ForcedClient) ? ForcedClient : 0;
	for (int32 Try = 0; Try < 50 && !Clients.IsValidIndex(ForcedClient); ++Try)
	{
		ClientIndex = FMath::RandRange(0, Clients.Num() - 1);
		if (LivreurData::CountDemands(Clients[ClientIndex].Demands) > MaxDemands)
		{
			continue;
		}
		bool bDuplicate = GS && GS->Active.IsValid() && GS->Active.ClientIndex == ClientIndex;
		if (GS)
		{
			for (const FLivreurContract& C : GS->Available)
			{
				bDuplicate |= (C.ClientIndex == ClientIndex);
			}
		}
		if (!bDuplicate)
		{
			break;
		}
	}
	const FClientDef& Client = Clients[ClientIndex];

	FLivreurContract C;
	C.Id = ++ContractCounter;
	C.ClientIndex = ClientIndex;
	C.HouseIndex = PickHouseForClient(ClientIndex);
	C.OrderNumber = ClientOrders.FindRef(ClientIndex) + 1;
	if (GS)
	{
		// Plusieurs commandes du même client en attente : elles sont numérotées à la suite.
		if (GS->Active.IsValid() && GS->Active.ClientIndex == ClientIndex) { C.OrderNumber = FMath::Max(C.OrderNumber, GS->Active.OrderNumber + 1); }
		for (const FLivreurContract& Other : GS->Available)
		{
			if (Other.ClientIndex == ClientIndex) { C.OrderNumber = FMath::Max(C.OrderNumber, Other.OrderNumber + 1); }
		}
	}
	C.Demands = Client.Demands;
	if (Difficulty == ELivreurDifficulty::Facile)
	{
		C.Demands &= ~LivreurDemand::Ponctuel; // pas de chrono en mode facile
	}

	// Meubles adaptés au type de client
	TArray<const FFurnitureDef*> Pool;
	for (const FFurnitureDef& F : LivreurData::GetFurniture())
	{
		if (F.RequiredLevel > TeamLevel)
		{
			continue; // meuble pas encore débloqué
		}
		if ((Client.Kind == EClientKind::Entreprise && F.bOffice) || (Client.Kind == EClientKind::Particulier && F.bHome))
		{
			Pool.Add(&F);
			// Les meubles qui viennent d'être débloqués sortent plus souvent
			if (F.RequiredLevel >= TeamLevel - 1 && F.RequiredLevel > 1)
			{
				Pool.Add(&F);
			}
		}
	}
	const int32 MaxItems = LivreurProgress::MaxItemsForLevel(TeamLevel);
	int32 NumItems = FMath::RandRange(FMath::Max(1, MaxItems - 2), MaxItems);
	if (Client.Kind == EClientKind::Entreprise)
	{
		NumItems = FMath::Max(2, NumItems);
	}
	int32 Cartons = 0;
	int32 Price = 0;
	for (int32 i = 0; i < NumItems && Pool.Num() > 0; ++i)
	{
		const FFurnitureDef* F = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		if (Cartons + F->NumCartons > ADeliveryTruck::NumSlots)
		{
			break;
		}
		C.Items.Add(F->Id);
		Cartons += F->NumCartons;
		Price += F->Price;
	}
	if (C.Items.Num() == 0 && Pool.Num() > 0)
	{
		C.Items.Add(Pool[0]->Id);
		Price = Pool[0]->Price;
		Cartons = Pool[0]->NumCartons;
	}

	float PartCount = 0.f;
	for (const FName& Id : C.Items)
	{
		if (const FFurnitureDef* F = LivreurData::FindFurniture(Id)) { PartCount += F->Parts.Num(); }
	}
	const float Distance = FVector::Dist(HouseDefs[C.HouseIndex].Location, LivreurLayout::DepotCenter());
	C.TimeLimit = 120.f + Distance / 1500.f * 2.f + Cartons * 25.f + PartCount * 7.f;
	C.TimeLimit = FMath::RoundToFloat(C.TimeLimit * LivreurProgress::DifficultyTimeFactor(Difficulty) / 15.f) * 15.f; // 0 = sans limite
	C.Reward = FMath::RoundToInt((Price * (1.f + 0.25f * LivreurData::CountDemands(C.Demands)) + 30.f) * LivreurProgress::DifficultyRewardFactor(Difficulty));
	// Les clients fidèles paient un peu mieux (+5 % par commande précédente, 25 % max)
	C.Reward = FMath::RoundToInt(C.Reward * (1.f + 0.05f * FMath::Min(C.OrderNumber - 1, 5)));
	C.Reward = FMath::Max(0, FMath::RoundToInt(C.Reward * PayMultiplier));
	if (C.TimeLimit > 0.f)
	{
		C.TimeLimit = FMath::Max(30.f, FMath::RoundToFloat(C.TimeLimit * TimeLimitMultiplier / 15.f) * 15.f);
	}
	return C;
}

int32 ALivreurGameMode::PickHouseForClient(int32 ClientIndex)
{
	ALivreurGameState* GS = GetLivreurGameState();
	const TArray<FHouseDef>& HouseDefs = LivreurData::GetHouses();
	const FClientDef* Client = LivreurData::GetClient(ClientIndex);
	const int32 Districts = GS ? GS->UnlockedDistricts : 1;
	if (!Client)
	{
		return 0;
	}
	auto IsActiveHouse = [GS](int32 i) { return GS && GS->Active.IsValid() && GS->Active.HouseIndex == i; };
	auto IsUsable = [&](int32 i)
	{
		return HouseDefs.IsValidIndex(i) && HouseDefs[i].Kind == Client->Kind && HouseDefs[i].District < Districts
			&& Houses.IsValidIndex(i) && Houses[i] != nullptr && !IsActiveHouse(i);
	};

	// Un client qui a déjà commandé habite toujours au même endroit.
	if (const int32* Home = ClientHomes.Find(ClientIndex))
	{
		if (IsUsable(*Home))
		{
			return *Home;
		}
	}

	TSet<int32> OtherHomes;
	for (const TPair<int32, int32>& It : ClientHomes)
	{
		if (It.Key != ClientIndex) { OtherHomes.Add(It.Value); }
	}
	TSet<int32> OnBoard;
	if (GS)
	{
		for (const FLivreurContract& C : GS->Available) { OnBoard.Add(C.HouseIndex); }
	}

	// Par ordre de préférence : maison libre et sans occupant, maison libre, n'importe quelle maison.
	TArray<int32> Candidates;
	for (int32 Pass = 0; Pass < 3 && Candidates.Num() == 0; ++Pass)
	{
		for (int32 i = 0; i < HouseDefs.Num(); ++i)
		{
			if (!IsUsable(i)) { continue; }
			if (Pass == 0 && (OtherHomes.Contains(i) || OnBoard.Contains(i))) { continue; }
			if (Pass == 1 && OnBoard.Contains(i)) { continue; }
			Candidates.Add(i);
		}
	}
	if (Candidates.Num() == 0)
	{
		return ClientHomes.Contains(ClientIndex) ? ClientHomes[ClientIndex] : 0;
	}
	const int32 House = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	if (!ClientHomes.Contains(ClientIndex) || !IsUsable(ClientHomes[ClientIndex]))
	{
		ClientHomes.Add(ClientIndex, House);
	}
	return House;
}

void ALivreurGameMode::RefillContracts()
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS)
	{
		return;
	}
	// Les commandes promises par les clients fidèles arrivent en priorité le jour prévu.
	for (int32 i = 0; i < GS->Planned.Num(); )
	{
		const FLivreurPlannedOrder P = GS->Planned[i];
		const bool bBusy = GS->Active.IsValid() && GS->Active.ClientIndex == P.ClientIndex;
		if (P.Day > GS->Day || bBusy || !LivreurData::GetClient(P.ClientIndex))
		{
			++i;
			continue;
		}
		int32 Slot = INDEX_NONE;
		if (GS->Available.Num() >= 3)
		{
			// Tableau plein : la commande fidèle remplace la dernière commande ordinaire.
			for (int32 k = GS->Available.Num() - 1; k >= 0; --k)
			{
				if (GS->Available[k].OrderNumber <= 1) { Slot = k; break; }
			}
			if (Slot == INDEX_NONE)
			{
				break; // que des commandes fidèles : on attend qu'une place se libère
			}
		}
		const FLivreurContract C = GenerateContract(P.ClientIndex);
		if (Slot == INDEX_NONE) { GS->Available.Add(C); }
		else { GS->Available[Slot] = C; }
		GS->Planned.RemoveAt(i);
		if (const FClientDef* Client = LivreurData::GetClient(P.ClientIndex))
		{
			NotifyAll(FString::Printf(TEXT("Nouvelle commande de %s, client fidèle (%de commande) !"), *Client->Name, C.OrderNumber), ColInfo);
		}
	}
	while (GS->Available.Num() < 3)
	{
		GS->Available.Add(GenerateContract());
	}
	GS->ForceNetUpdate();
}

bool ALivreurGameMode::AcceptContract(int32 Index, ALivreurCharacter* By)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS)
	{
		return false;
	}
	if (GS->Active.IsValid())
	{
		if (By) { By->NotifyOwner(TEXT("Une commande est déjà en cours !"), ColWarn); }
		return false;
	}
	if (!GS->Available.IsValidIndex(Index) || !Houses.IsValidIndex(GS->Available[Index].HouseIndex) || !Houses[GS->Available[Index].HouseIndex])
	{
		return false;
	}

	FLivreurContract C = GS->Available[Index];
	GS->Available.RemoveAt(Index);
	C.StartServerTime = (float)GS->GetServerWorldTimeSeconds();
	GS->Active = C;
	bWarnedHalf = bWarnedLate = false;

	AClientHouse* House = Houses[C.HouseIndex];
	ClearHouse(House);
	House->SetClient(C.ClientIndex);

	UWorld* World = GetWorld();
	int32 CartonSlot = 0;
	int32 AutoLoaded = 0;
	// Quai de chargement (amélioration du dépôt) : les cartons vont directement dans le camion garé au dépôt.
	const bool bAutoLoad = LivreurProgress::DepotAutoLoad(GS->GetUpgrade(EUpgradeKind::Depot)) && Truck
		&& FVector::Dist2D(Truck->GetActorLocation(), LivreurLayout::TruckParking().GetLocation()) < 900.f;
	for (int32 Item = 0; Item < C.Items.Num(); ++Item)
	{
		const FFurnitureDef* Def = LivreurData::FindFurniture(C.Items[Item]);
		if (!Def) { continue; }

		const FTransform MarkerT = House->GetSlotTransform(Item, *Def);
		if (APlacementMarker* Marker = World->SpawnActorDeferred<APlacementMarker>(*MarkerClass, MarkerT, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Marker->InitMarker(C.Id, Def->Id, C.Has(LivreurDemand::Maniaque));
			Marker->FinishSpawning(MarkerT);
		}

		for (int32 Carton = 0; Carton < Def->NumCartons; ++Carton)
		{
			const FTransform CartonT(FRotator(0.f, 0.f, 0.f), LivreurLayout::CartonSpawnLocation(CartonSlot++));
			if (ACartonActor* Box = World->SpawnActorDeferred<ACartonActor>(*CartonClass, CartonT, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Box->InitCarton(C.Id, Def->Id, Item, Carton, Def->NumCartons);
				Box->FinishSpawning(CartonT);
				if (bAutoLoad && Truck->HasFreeSlot() && Truck->LoadCargo(Box))
				{
					++AutoLoaded;
				}
			}
		}
	}

	RefillContracts();
	GS->ForceNetUpdate();

	const FClientDef* Client = LivreurData::GetClient(C.ClientIndex);
	const FHouseDef& HouseDef = LivreurData::GetHouses()[C.HouseIndex];
	NotifyAll(FString::Printf(TEXT("Commande acceptée par %s : %d colis à livrer chez %s, %s."),
		By ? *By->GetDisplayName() : TEXT("l'équipe"), CartonSlot, Client ? *Client->Name : TEXT("?"), *HouseDef.Address), ColGood);
	LivreurAudio::PlayAll(this, ELivreurSound::OrderAccepted, FVector::ZeroVector, true);
	if (AutoLoaded > 0 && AutoLoaded == CartonSlot)
	{
		NotifyAll(TEXT("Quai de chargement : tous les cartons sont déjà dans le camion. En route !"), ColGood);
	}
	else
	{
		NotifyAll(TEXT("Chargez les cartons de la zone de préparation dans le camion !"), ColInfo);
	}
	if (Client && C.Demands != 0)
	{
		NotifyAll(FString::Printf(TEXT("Client exigeant — %s"), *LivreurData::DescribeDemands(C.Demands)), ColWarn);
		ClientSays(Client->Complaint);
	}
	BP_OnContractAccepted(C, By);
	return true;
}

void ALivreurGameMode::AbandonContract(const FString& ByName)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS || !GS->Active.IsValid())
	{
		return;
	}
	const FLivreurContract C = GS->Active;
	if (const FClientDef* Client = LivreurData::GetClient(C.ClientIndex))
	{
		ClientSays(Client->AngryQuote);
	}
	ClearContractActors(C.Id, true);
	if (Houses.IsValidIndex(C.HouseIndex) && Houses[C.HouseIndex])
	{
		Houses[C.HouseIndex]->SetClient(-1);
	}
	GS->Active = FLivreurContract();
	GS->Reputation = FMath::Clamp(GS->Reputation - 0.3f, 0.f, 5.f);
	RefillContracts();
	GS->ForceNetUpdate();
	NotifyAll(FString::Printf(TEXT("Commande abandonnée%s%s. Réputation -0.3"), ByName.IsEmpty() ? TEXT("") : TEXT(" par "), *ByName), ColBad);
	SaveCareer();
}

void ALivreurGameMode::ClearContractActors(int32 ContractId, bool bKeepDelivered)
{
	TArray<AActor*> ToDestroy;
	for (TActorIterator<ACarryableActor> It(GetWorld()); It; ++It)
	{
		if (It->ContractId != ContractId || Cast<APackagingActor>(*It)) { continue; }
		if (const AFurnitureActor* F = Cast<AFurnitureActor>(*It))
		{
			if (bKeepDelivered && F->IsDelivered()) { continue; }
		}
		ToDestroy.Add(*It);
	}
	for (TActorIterator<APlacementMarker> It(GetWorld()); It; ++It)
	{
		if (It->GetContractId() == ContractId) { ToDestroy.Add(*It); }
	}
	for (AActor* A : ToDestroy)
	{
		ACarryableActor* Item = Cast<ACarryableActor>(A);
		if (Item && Item->Carrier)
		{
			Item->Carrier->Server_ReleaseCarried();
		}
		if (Item && Item->InTruck)
		{
			Item->InTruck->RemoveCargo(Item);
		}
		A->Destroy();
	}
}

void ALivreurGameMode::ClearHouse(AClientHouse* House)
{
	if (!House)
	{
		return;
	}
	// Les meubles d'une ancienne livraison et les emballages oubliés disparaissent quand un nouveau client emménage.
	TArray<AActor*> ToDestroy;
	for (TActorIterator<ACarryableActor> It(GetWorld()); It; ++It)
	{
		if (It->GetItemState() == EItemState::Porte || It->GetItemState() == EItemState::DansCamion) { continue; }
		if (House->IsInside(It->GetActorLocation()))
		{
			ToDestroy.Add(*It);
		}
	}
	for (AActor* A : ToDestroy)
	{
		A->Destroy();
	}
}

AClientHouse* ALivreurGameMode::GetActiveHouse() const
{
	const ALivreurGameState* GS = GetLivreurGameState();
	if (GS && GS->Active.IsValid() && Houses.IsValidIndex(GS->Active.HouseIndex))
	{
		return Houses[GS->Active.HouseIndex];
	}
	return nullptr;
}

TArray<APlacementMarker*> ALivreurGameMode::GetMarkers(int32 ContractId) const
{
	TArray<APlacementMarker*> Out;
	for (TActorIterator<APlacementMarker> It(GetWorld()); It; ++It)
	{
		if (It->GetContractId() == ContractId) { Out.Add(*It); }
	}
	return Out;
}

AFurnitureActor* ALivreurGameMode::FindFurniture(int32 ContractId, int32 ItemIndex) const
{
	for (TActorIterator<AFurnitureActor> It(GetWorld()); It; ++It)
	{
		if (It->ContractId == ContractId && It->GetItemIndex() == ItemIndex) { return *It; }
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// Déballage, montage, installation
// ---------------------------------------------------------------------------

void ALivreurGameMode::UnboxCarton(ACartonActor* Carton, ALivreurCharacter* By)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!Carton || !GS)
	{
		return;
	}
	if (!GS->Active.IsValid() || Carton->ContractId != GS->Active.Id)
	{
		if (By) { By->NotifyOwner(TEXT("Ce carton ne fait pas partie de la commande en cours."), ColWarn); }
		return;
	}
	AClientHouse* House = GetActiveHouse();
	if (!House || !House->IsInside(Carton->GetActorLocation()))
	{
		if (By) { By->NotifyOwner(TEXT("On ouvre les cartons chez le client, pas ici !"), ColWarn); }
		return;
	}
	const FFurnitureDef* Def = LivreurData::FindFurniture(Carton->GetFurnitureId());
	if (!Def)
	{
		return;
	}

	const FTransform T = Carton->GetActorTransform();
	AFurnitureActor* Kit = FindFurniture(Carton->ContractId, Carton->GetItemIndex());
	if (!Kit)
	{
		const FTransform KitT(FRotator(0.f, T.Rotator().Yaw, 0.f), T.GetLocation());
		Kit = GetWorld()->SpawnActorDeferred<AFurnitureActor>(*FurnitureClass, KitT, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Kit)
		{
			Kit->InitFurniture(Carton->ContractId, Def->Id, Carton->GetItemIndex(), Def->NumCartons);
			Kit->FinishSpawning(KitT);
		}
	}
	if (Kit)
	{
		Kit->AddCarton(Carton->GetDamage());
	}

	// Les emballages restent sur place...
	// ... en deux tas à trier : le carton et le plastique
	for (EPackagingKind PackKind : { EPackagingKind::Carton, EPackagingKind::Plastique })
	{
		const float Side = PackKind == EPackagingKind::Carton ? 90.f : -90.f;
		const FVector PackLoc = T.GetLocation() + FRotator(0.f, T.Rotator().Yaw + 90.f, 0.f).Vector() * Side;
		const FTransform PackT(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), PackLoc);
		if (APackagingActor* Pack = GetWorld()->SpawnActorDeferred<APackagingActor>(*PackagingClass, PackT, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Pack->InitPackaging(PackKind);
			Pack->ContractId = Carton->ContractId;
			Pack->FinishSpawning(PackT);
		}
	}

	LivreurAudio::PlayAll(this, ELivreurSound::Cutter, T.GetLocation());
	if (By && Carton->GetDamage() > 25.f)
	{
		By->NotifyOwner(TEXT("Aïe... ce carton a bien souffert pendant le trajet."), ColWarn);
	}
	BP_OnCartonUnboxed(Carton, By);
	Carton->Destroy();

	if (Kit && By)
	{
		if (Kit->IsReadyToAssemble())
		{
			By->NotifyOwner(FString::Printf(TEXT("Kit %s prêt : choisissez le bon outil (1-5) et maintenez le clic gauche."), *Def->Name), ColInfo);
		}
		else
		{
			By->NotifyOwner(FString::Printf(TEXT("%s : encore %d carton(s) à ouvrir."), *Def->Name, Kit->GetCartonsNeeded() - Kit->GetCartonsUnpacked()), ColInfo);
		}
	}
}

void ALivreurGameMode::OnAssemblyStep(AFurnitureActor* Furniture, ALivreurCharacter* By, bool bCorrect)
{
	ALivreurGameState* GS = GetLivreurGameState();
	ALivreurPlayerState* PS = By ? By->GetPlayerState<ALivreurPlayerState>() : nullptr;
	if (!Furniture)
	{
		return;
	}
	BP_OnAssemblyStep(Furniture, By, bCorrect);
	if (bCorrect)
	{
		if (PS) { ++PS->StepsBuilt; }
		if (Furniture->IsAssembled())
		{
			LivreurAudio::PlayAll(this, ELivreurSound::FurnitureDone, Furniture->GetActorLocation());
			NotifyAll(FString::Printf(TEXT("%s monté par %s ! Portez-le sur son emplacement (contour au sol)."),
				*Furniture->GetItemName(), By ? *By->GetDisplayName() : TEXT("l'équipe")), ColGood);
		}
		return;
	}

	if (PS) { ++PS->Mistakes; }
	LivreurAudio::PlayAll(this, ELivreurSound::StepWrong, Furniture->GetActorLocation());
	if (By)
	{
		By->NotifyOwner(FString::Printf(TEXT("Mauvais outil : le %s ne convient pas ! Relisez bien la notice."),
			*LivreurData::GetToolName(By->GetTool())), ColBad);
	}
	if (GS && GS->Active.IsValid() && GS->Active.Has(LivreurDemand::Perfectionniste) && ComplaintCooldown <= 0.f)
	{
		ComplaintCooldown = 8.f;
		ClientSays(TEXT("J'ai vu ça ! Ce n'était PAS le bon outil !"));
	}
}

void ALivreurGameMode::OnFurnitureDropped(AFurnitureActor* Furniture, ALivreurCharacter* By)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!Furniture || !GS || !Furniture->IsAssembled())
	{
		return;
	}
	APlacementMarker* Best = nullptr;
	float BestDist = 170.f;
	for (APlacementMarker* M : GetMarkers(Furniture->ContractId))
	{
		if (M->IsFilled() || M->GetFurnitureId() != Furniture->GetFurnitureId()) { continue; }
		const float Dist = FVector::Dist2D(M->GetActorLocation(), Furniture->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = M;
		}
	}
	if (!Best)
	{
		return;
	}

	if (Best->IsStrict())
	{
		// Client maniaque : pas d'aimantation, la précision est notée.
		const float Angle = FMath::Abs(FRotator::NormalizeAxis(Furniture->GetActorRotation().Yaw - Best->GetActorRotation().Yaw));
		Furniture->PlacementError = BestDist + Angle * 1.2f;
		Furniture->SetActorLocation(FVector(Furniture->GetActorLocation().X, Furniture->GetActorLocation().Y, Best->GetActorLocation().Z));
		const FString Quality = Furniture->PlacementError < 12.f ? TEXT("précision parfaite") : (Furniture->PlacementError < 25.f ? TEXT("précision correcte") : TEXT("c'est un peu de travers..."));
		if (By) { By->NotifyOwner(FString::Printf(TEXT("Meuble posé (%s). Reprenez-le pour ajuster si besoin."), *Quality), Furniture->PlacementError < 25.f ? ColGood : ColWarn); }
	}
	else
	{
		Furniture->SetActorLocationAndRotation(Best->GetActorLocation(), Best->GetActorRotation());
		Furniture->PlacementError = 0.f;
	}
	Best->SetFilled(true);
	LivreurAudio::PlayAll(this, ELivreurSound::Placed, Best->GetActorLocation());
	Furniture->Marker = Best;
	Furniture->SetItemState(EItemState::Place);

	bool bAllFilled = true;
	for (APlacementMarker* M : GetMarkers(Furniture->ContractId))
	{
		bAllFilled &= M->IsFilled();
	}
	if (bAllFilled)
	{
		const FClientDef* Client = LivreurData::GetClient(GS->Active.ClientIndex);
		NotifyAll(FString::Printf(TEXT("Tout est installé ! Allez faire signer le bon de livraison à %s (devant chez lui)."), Client ? *Client->Name : TEXT("le client")), ColGood);
	}
}

void ALivreurGameMode::OnTruckImpact(float Damage, int32 CartonsHit)
{
	BP_OnTruckImpact(Damage, CartonsHit);
	ALivreurGameState* GS = GetLivreurGameState();
	if (CartonsHit > 0)
	{
		NotifyAll(FString::Printf(TEXT("BOUM ! %d carton(s) secoué(s) (+%d %% de dégâts)."), CartonsHit, FMath::RoundToInt(Damage)), ColBad);
		if (GS && GS->Active.IsValid() && GS->Active.Has(LivreurDemand::Soigneux) && ComplaintCooldown <= 0.f)
		{
			ComplaintCooldown = 8.f;
			ClientSays(TEXT("(au téléphone) J'espère que vous ne secouez pas mes cartons !!"));
		}
	}
	else
	{
		NotifyAll(TEXT("BOUM ! Attention à la conduite..."), ColWarn);
	}
}

void ALivreurGameMode::ResetTruck()
{
	if (Truck)
	{
		Truck->ResetTo(LivreurLayout::TruckParking());
		NotifyAll(TEXT("Le camion a été remorqué jusqu'au dépôt."), ColInfo);
	}
}

void ALivreurGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ComplaintCooldown -= DeltaSeconds;

	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS || !GS->Active.IsValid())
	{
		return;
	}
	const float Elapsed = GS->GetActiveElapsed();
	const float Limit = GS->Active.TimeLimit;
	if (Limit <= 0.f)
	{
		return; // mode facile : pas de chrono
	}
	const bool bStrict = GS->Active.Has(LivreurDemand::Ponctuel);
	if (!bWarnedHalf && Elapsed > Limit * 0.75f)
	{
		bWarnedHalf = true;
		NotifyAll(FString::Printf(TEXT("Plus que %s avant la fin du délai !"), *LivreurStatics::FormatTime(Limit - Elapsed)), ColWarn);
		if (bStrict) { ClientSays(TEXT("(au téléphone) Vous arrivez bientôt ? Je vous rappelle que je suis pressé !")); }
	}
	if (!bWarnedLate && Elapsed > Limit)
	{
		bWarnedLate = true;
		NotifyAll(TEXT("Délai dépassé ! Le client ne va pas être content..."), ColBad);
		if (bStrict) { ClientSays(TEXT("(au téléphone) VOUS ÊTES EN RETARD !")); }
	}
}

// ---------------------------------------------------------------------------
// Fin de livraison
// ---------------------------------------------------------------------------

void ALivreurGameMode::TalkToClient(AClientHouse* House, ALivreurCharacter* By)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!House || !GS)
	{
		return;
	}
	const FClientDef* Client = LivreurData::GetClient(House->GetClientIndex());
	if (!Client)
	{
		return;
	}
	if (!GS->Active.IsValid() || GS->Active.HouseIndex != House->GetHouseIndex())
	{
		if (By) { By->NotifyOwner(FString::Printf(TEXT("%s : « Merci encore pour la dernière fois ! »"), *Client->Name), ColClient); }
		return;
	}

	TArray<FString> Missing;
	for (APlacementMarker* M : GetMarkers(GS->Active.Id))
	{
		if (!M->IsFilled())
		{
			const FFurnitureDef* Def = LivreurData::FindFurniture(M->GetFurnitureId());
			Missing.Add(Def ? Def->Name : FString(TEXT("?")));
		}
	}
	if (Missing.Num() > 0)
	{
		if (By)
		{
			By->NotifyOwner(FString::Printf(TEXT("%s : « Il me manque encore : %s. »"), *Client->Name, *FString::Join(Missing, TEXT(", "))), ColClient);
			By->NotifyOwner(FString::Printf(TEXT("Exigences de ce client : %s"), *LivreurData::DescribeDemands(Client->Demands)), ColInfo);
		}
		return;
	}
	CompleteContract(House);
}

void ALivreurGameMode::CompleteContract(AClientHouse* House)
{
	ALivreurGameState* GS = GetLivreurGameState();
	if (!GS || !GS->Active.IsValid())
	{
		return;
	}
	const FLivreurContract C = GS->Active;
	const FClientDef* Client = LivreurData::GetClient(C.ClientIndex);
	const float Elapsed = GS->GetActiveElapsed();

	// Collecte des mesures
	TArray<AFurnitureActor*> Furniture;
	for (TActorIterator<AFurnitureActor> It(GetWorld()); It; ++It)
	{
		if (It->ContractId == C.Id) { Furniture.Add(*It); }
	}
	float DamageSum = 0.f, PlacementSum = 0.f;
	int32 Mistakes = 0;
	for (AFurnitureActor* F : Furniture)
	{
		DamageSum += F->GetAverageCartonDamage();
		PlacementSum += F->PlacementError;
		Mistakes += F->GetMistakes();
	}
	const float AvgDamage = Furniture.Num() > 0 ? DamageSum / Furniture.Num() : 0.f;
	const float AvgPlacement = Furniture.Num() > 0 ? PlacementSum / Furniture.Num() : 0.f;
	int32 Packaging = 0;
	for (TActorIterator<APackagingActor> It(GetWorld()); It; ++It)
	{
		if (It->GetItemState() == EItemState::Libre && House->IsInside(It->GetActorLocation())) { ++Packaging; }
	}

	// Notation
	float Stars = 5.f;
	TArray<FString> Lines;
	const bool bNoLimit = C.TimeLimit <= 0.f;
	const bool bLate = !bNoLimit && Elapsed > C.TimeLimit;
	const float PenaltyFactor = LivreurProgress::DifficultyPenaltyFactor(GS->Difficulty);
	if (C.Has(LivreurDemand::Ponctuel))
	{
		if (bLate) { Stars -= 2.f; Lines.Add(FString::Printf(TEXT("[Ponctuel] En retard de %s : -2"), *LivreurStatics::FormatTime(Elapsed - C.TimeLimit))); }
		else { Lines.Add(TEXT("[Ponctuel] Délai respecté")); }
	}
	else if (bLate)
	{
		Stars -= 0.5f;
		Lines.Add(TEXT("Un peu en retard : -0.5"));
	}
	else
	{
		Lines.Add(bNoLimit ? FString(TEXT("Mode facile : pas de délai")) : FString(TEXT("Livré dans les temps")));
	}

	if (C.Has(LivreurDemand::Soigneux))
	{
		if (AvgDamage > 5.f) { Stars -= 2.f; Lines.Add(FString::Printf(TEXT("[Soigneux] Cartons abîmés (%d %%) : -2"), FMath::RoundToInt(AvgDamage))); }
		else { Lines.Add(TEXT("[Soigneux] Cartons intacts")); }
	}
	else if (AvgDamage > 30.f) { Stars -= 1.f; Lines.Add(TEXT("Cartons très abîmés : -1")); }
	else if (AvgDamage > 10.f) { Stars -= 0.5f; Lines.Add(TEXT("Cartons un peu abîmés : -0.5")); }

	if (C.Has(LivreurDemand::Perfectionniste))
	{
		if (Mistakes > 0) { Stars -= 2.f; Lines.Add(FString::Printf(TEXT("[Perfectionniste] %d erreur(s) d'outil : -2"), Mistakes)); }
		else { Lines.Add(TEXT("[Perfectionniste] Montage sans faute")); }
	}
	else if (Mistakes > 0)
	{
		const float Penalty = FMath::Min(1.5f, 0.25f * Mistakes * PenaltyFactor);
		Stars -= Penalty;
		Lines.Add(FString::Printf(TEXT("%d erreur(s) d'outil : -%.2f"), Mistakes, Penalty));
	}

	if (C.Has(LivreurDemand::Maniaque))
	{
		if (AvgPlacement > 25.f) { Stars -= 2.f; Lines.Add(TEXT("[Maniaque] Meubles de travers : -2")); }
		else if (AvgPlacement > 12.f) { Stars -= 1.f; Lines.Add(TEXT("[Maniaque] Placement approximatif : -1")); }
		else { Lines.Add(TEXT("[Maniaque] Placement millimétré")); }
	}

	if (C.Has(LivreurDemand::Propre))
	{
		if (Packaging > 0) { Stars -= 1.5f; Lines.Add(FString::Printf(TEXT("[Propre] %d tas d'emballages oubliés : -1.5"), Packaging)); }
		else { Lines.Add(TEXT("[Propre] Rien ne traîne")); }
	}
	else if (Packaging > 0)
	{
		const float Penalty = FMath::Min(1.f, 0.125f * Packaging * PenaltyFactor);
		Stars -= Penalty;
		Lines.Add(FString::Printf(TEXT("%d tas d'emballages oubliés : -%.2f"), Packaging, Penalty));
	}

	Stars = FMath::Clamp(Stars, 0.f, 5.f);
	const float DepotBonus = LivreurProgress::DepotPayBonus(GS->GetUpgrade(EUpgradeKind::Depot));
	const int32 Pay = FMath::RoundToInt(C.Reward * FMath::Max(0.2f, Stars / 5.f) * (1.f + DepotBonus));
	if (DepotBonus > 0.f) { Lines.Add(FString::Printf(TEXT("Prime du dépôt : +%d %%"), FMath::RoundToInt(DepotBonus * 100.f))); }
	const bool bFast = bNoLimit ? Stars >= 4.75f : (Stars >= 4.5f && Elapsed < C.TimeLimit * 0.65f);
	const int32 Tip = bFast ? FMath::RoundToInt(C.Reward * 0.15f) : 0;
	if (Tip > 0) { Lines.Add(bNoLimit ? FString(TEXT("Travail impeccable : pourboire !")) : FString(TEXT("Livraison éclair : pourboire !"))); }

	// Expérience pour toute l'équipe
	float PartTotal = 0.f;
	for (const FName& Id : C.Items)
	{
		if (const FFurnitureDef* Def = LivreurData::FindFurniture(Id)) { PartTotal += Def->Parts.Num(); }
	}
	const int32 XPGain = FMath::RoundToInt((30.f + 12.f * C.Items.Num() + 2.f * PartTotal + 8.f * LivreurData::CountDemands(C.Demands))
		* (0.3f + 0.7f * Stars / 5.f) * LivreurProgress::DifficultyXPFactor(GS->Difficulty) * XPMultiplier);
	Lines.Add(FString::Printf(TEXT("Expérience : +%d XP pour chaque livreur"), XPGain));

	GS->Money += Pay + Tip;
	BP_OnMoneyChanged(Pay + Tip, GS->Money, FString::Printf(TEXT("Livraison %s"), Client ? *Client->Name : TEXT("")));
	GS->Reputation = FMath::Clamp(FMath::Lerp(GS->Reputation, Stars, 0.25f), 0.f, 5.f);
	GS->CompletedContracts++;
	GS->Day = 1 + GS->CompletedContracts / 3;

	// Client fidèle : un client satisfait peut recommander, aujourd'hui ou un autre jour.
	const int32 PreviousOrders = ClientOrders.FindRef(C.ClientIndex);
	ClientOrders.Add(C.ClientIndex, FMath::Max(PreviousOrders, C.OrderNumber));
	if (C.OrderNumber > 1)
	{
		Lines.Add(FString::Printf(TEXT("Client fidèle : %de commande"), C.OrderNumber));
	}
	bool bAlreadyPlanned = false;
	for (const FLivreurPlannedOrder& P : GS->Planned) { bAlreadyPlanned |= (P.ClientIndex == C.ClientIndex); }
	FString RepeatMessage;
	if (!bAlreadyPlanned && Stars >= 3.f && FMath::FRand() < FMath::Lerp(0.3f, 0.75f, (Stars - 3.f) / 2.f))
	{
		FLivreurPlannedOrder P;
		P.ClientIndex = C.ClientIndex;
		const int32 Delay = FMath::RandRange(0, 2);
		P.Day = GS->Day + Delay;
		GS->Planned.Add(P);
		const FString Name = Client ? Client->Name : FString(TEXT("Le client"));
		RepeatMessage = Delay == 0
			? FString::Printf(TEXT("%s est ravi(e) et repasse déjà commande aujourd'hui !"), *Name)
			: FString::Printf(TEXT("%s est ravi(e) et repassera commande le jour %d."), *Name, P.Day);
		Lines.Add(Delay == 0 ? FString(TEXT("Le client va repasser commande aujourd'hui")) : FString::Printf(TEXT("Le client repassera commande le jour %d"), P.Day));
	}

	FLivreurSummary Summary;
	Summary.Serial = GS->LastSummary.Serial + 1;
	Summary.ClientName = Client ? Client->Name : FString(TEXT("?"));
	Summary.Stars = Stars;
	Summary.Pay = Pay;
	Summary.Tip = Tip;
	Summary.Elapsed = Elapsed;
	Summary.Lines = Lines;
	Summary.Quote = Client ? (Stars >= 3.5f ? Client->HappyQuote : Client->AngryQuote) : FString();
	GS->LastSummary = Summary;
	BP_OnContractCompleted(Summary);

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (ALivreurPlayerState* LPS = Cast<ALivreurPlayerState>(PS)) { ++LPS->Deliveries; }
	}

	for (AFurnitureActor* F : Furniture)
	{
		F->SetDelivered();
	}
	for (APlacementMarker* M : GetMarkers(C.Id))
	{
		M->Destroy();
	}
	GS->Active = FLivreurContract();
	RefillContracts();
	GS->ForceNetUpdate();

	NotifyAll(FString::Printf(TEXT("Livraison terminée : %.1f/5 — %s gagnés. Retour au dépôt pour la prochaine commande !"),
		Stars, *LivreurStatics::FormatMoney(Pay + Tip)), ColGood);
	if (!RepeatMessage.IsEmpty())
	{
		NotifyAll(RepeatMessage, ColInfo);
	}
	LivreurAudio::PlayAll(this, ELivreurSound::DeliveryDone, FVector::ZeroVector, true);
	AwardExperience(XPGain);
	SaveCareer();
}

// ---------------------------------------------------------------------------
// Sauvegarde de la carrière (hôte)
// ---------------------------------------------------------------------------

void ALivreurGameMode::LoadCareer()
{
	ALivreurGameState* GS = GetLivreurGameState();
	ULivreurGameInstance* GI = GetGameInstance<ULivreurGameInstance>();
	if (GS && GI)
	{
		GI->LoadCareer(GS->Money, GS->Reputation, GS->CompletedContracts);
		if (GS->CompletedContracts == 0 && GS->Money == 0)
		{
			GS->Money = StartingMoney; // nouvelle carrière : argent de départ réglable dans BP_ModeDeJeu
		}
		GS->Day = 1 + GS->CompletedContracts / 3;
		GS->Upgrades = GI->LoadUpgrades();
		GI->LoadClientHistory(ClientHomes, ClientOrders, GS->Planned);
	}
}

void ALivreurGameMode::SaveCareer()
{
	ALivreurGameState* GS = GetLivreurGameState();
	ULivreurGameInstance* GI = GetGameInstance<ULivreurGameInstance>();
	if (GS && GI)
	{
		GI->SaveCareer(GS->Money, GS->Reputation, GS->CompletedContracts);
		GI->SaveUpgrades(GS->Upgrades);
		GI->SaveClientHistory(ClientHomes, ClientOrders, GS->Planned);
	}
}
