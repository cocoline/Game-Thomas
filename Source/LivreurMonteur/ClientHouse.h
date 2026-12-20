#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivreurInteractable.h"
#include "LivreurMannequin.h"
#include "ClientHouse.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
struct FFurnitureDef;
struct FHouseDef;

/**
 * Maison d'un particulier ou locaux d'une entreprise.
 * Le client (PNJ) attend devant chez lui et signe le bon de livraison.
 */
UCLASS()
class LIVREURMONTEUR_API AClientHouse : public AActor, public ILivreurInteractable
{
	GENERATED_BODY()

public:
	AClientHouse();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** A appeler avant FinishSpawning. */
	void InitHouse(int32 InHouseIndex) { HouseIndex = InHouseIndex; }

	void SetClient(int32 InClientIndex);
	int32 GetClientIndex() const { return ClientIndex; }
	int32 GetHouseIndex() const { return HouseIndex; }
	const FHouseDef* GetDef() const;

	/** Emplacement n°Slot pour un meuble, en coordonnées monde. */
	FTransform GetSlotTransform(int32 Slot, const FFurnitureDef& Def) const;

	/** Intérieur de la maison + jardin devant (là où l'on peut déballer). */
	bool IsInside(const FVector& WorldLocation) const;

	/** Point de destination pour le GPS (devant la porte). */
	FVector GetDeliveryPoint() const;

	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) override;
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;

protected:
	UFUNCTION() void OnRep_HouseIndex();
	UFUNCTION() void OnRep_Client();

	void BuildGeometry();
	void UpdateClientVisuals();
	bool IsActiveDeliveryComplete() const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> NpcRoot;
	UPROPERTY(VisibleAnywhere) FMannequinParts Npc;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Sign;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> NpcName;

	UPROPERTY(ReplicatedUsing = OnRep_HouseIndex) int32 HouseIndex = -1;
	UPROPERTY(ReplicatedUsing = OnRep_Client) int32 ClientIndex = -1;

	bool bBuilt = false;
	float Time = 0.f;
};
