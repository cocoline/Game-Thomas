#pragma once

#include "CoreMinimal.h"
#include "CarryableActor.h"
#include "CartonActor.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/** Carton de meuble en kit. A charger dans le camion puis à ouvrir chez le client. */
UCLASS()
class LIVREURMONTEUR_API ACartonActor : public ACarryableActor
{
	GENERATED_BODY()

public:
	ACartonActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** A appeler avant FinishSpawning. */
	void InitCarton(int32 InContractId, FName InFurnitureId, int32 InItemIndex, int32 InCartonIndex, int32 InCartonCount);

	void AddDamage(float Amount);
	float GetDamage() const { return Damage; }
	FName GetFurnitureId() const { return FurnitureId; }
	int32 GetItemIndex() const { return ItemIndex; }

	virtual FVector GetHalfExtent() const override;
	virtual FString GetItemName() const override;
	virtual float GetSpeedFactor() const override;
	virtual bool CanLoadInTruck() const override { return true; }

	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const override;
	virtual bool GetUseInfo(const ALivreurCharacter* By, ELivreurTool Tool, FText& OutText, float& OutDuration) const override;
	virtual void Use(ALivreurCharacter* By, ELivreurTool Tool) override;

protected:
	UFUNCTION()
	void OnRep_Visual();

	void UpdateVisual();

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Box;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Tape;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Sticker;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> LabelFront;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> LabelBack;

	UPROPERTY(ReplicatedUsing = OnRep_Visual) FName FurnitureId;
	UPROPERTY(ReplicatedUsing = OnRep_Visual) ECartonSize Size = ECartonSize::Moyen;
	UPROPERTY(ReplicatedUsing = OnRep_Visual) float Damage = 0.f;
	UPROPERTY(Replicated) int32 ItemIndex = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Visual) int32 CartonIndex = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Visual) int32 CartonCount = 1;
};
