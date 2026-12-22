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
	/** Calcul réel de l'objectif (GetObjective le met en cache 5 fois par seconde). */
	FVector ComputeObjective(ALivreurGameState* GS, FString& OutLabel) const;

	void Text(const FString& Str, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale = 1.f, bool bCenter = false);
	/** Taille à l'écran d'un texte dessiné avec Text() (Scale sans le facteur UI). */
	void MeasureText(const FString& Str, float& OutW, float& OutH, UFont* Font, float Scale = 1.f);
	void Panel(float X, float Y, float W, float H, const FLinearColor& Color = FLinearColor(0.02f, 0.035f, 0.075f, 0.74f));

	/**
	 * Polices du HUD : Roboto vectoriel, regénéré à la taille exacte d'affichage pour rester net
	 * (au lieu d'agrandir les petites polices bitmap du moteur).
	 */
	UFont* HudSmall() { return GetRoleFont(0); }
	UFont* HudMedium() { return GetRoleFont(1); }
	UFont* HudLarge() { return GetRoleFont(2); }
	UFont* GetRoleFont(int32 FontRole);
	/** Police réelle à utiliser pour un rôle et une échelle donnés ; InOutScale devient l'échelle résiduelle. */
	UFont* ResolveFont(UFont* Font, float& InOutScale);

	UPROPERTY(Transient) TArray<TObjectPtr<UFont>> RoleFonts;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<UFont>> SizedFonts;
	bool bFontsInitialized = false;

	TArray<FLivreurNotification> Notifications;
	int32 LastSummarySerial = -1;
	float SummaryShownAt = -100.f;
	float StartTime = 0.f;
	float UI = 1.f;

	// GPS
	TArray<FVector2D> GpsPath;
	float GpsTimer = 0.f;

	// Caches (optimisation : ces informations changent rarement, inutile de parcourir le monde à chaque image)
	mutable FVector CachedObjective = FVector::ZeroVector;
	mutable FString CachedObjectiveLabel;
	mutable double ObjectiveCacheTime = -1.0;
	TArray<FString> CachedItemLines;
	TArray<FLinearColor> CachedItemColors;
	double ItemCacheTime = -1.0;
	int32 ItemCacheContract = -1;
};
