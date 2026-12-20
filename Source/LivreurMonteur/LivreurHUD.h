#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "LivreurHUD.generated.h"

class UFont;
class ALivreurCharacter;
class ALivreurGameState;

struct FLivreurNotification
{
	FString Text;
	FLinearColor Color;
	float Time = 0.f;
};

/** HUD dessiné au Canvas : viseur, consignes, ceinture d'outils, commande, GPS, bilan. */
UCLASS()
class LIVREURMONTEUR_API ALivreurHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	void AddNotification(const FString& Text, const FLinearColor& Color);

protected:
	void DrawCrosshairAndPrompts(ALivreurCharacter* Char);
	void DrawToolbar(ALivreurCharacter* Char);
	void DrawStatus(ALivreurGameState* GS);
	void DrawContract(ALivreurGameState* GS);
	void DrawCompass(ALivreurGameState* GS, ALivreurCharacter* Char);
	void DrawNotifications();
	void DrawSummary(ALivreurGameState* GS);
	void DrawDriving(ALivreurCharacter* Char);
	void DrawHelp();
	void DrawGPS(ALivreurGameState* GS, ALivreurCharacter* Char);

	/** Objectif actuel (dépôt, cartons à charger, client). */
	FVector GetObjective(ALivreurGameState* GS, FString& OutLabel) const;

	void Text(const FString& Str, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale = 1.f, bool bCenter = false);
	void Panel(float X, float Y, float W, float H, const FLinearColor& Color = FLinearColor(0.f, 0.f, 0.f, 0.55f));

	TArray<FLivreurNotification> Notifications;
	int32 LastSummarySerial = -1;
	float SummaryShownAt = -100.f;
	float StartTime = 0.f;
	float UI = 1.f;

	// GPS
	TArray<FVector2D> GpsPath;
	float GpsTimer = 0.f;
};
