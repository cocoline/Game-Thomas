#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LivreurTypes.h"
#include "LivreurInteractable.generated.h"

class ALivreurCharacter;
class UPrimitiveComponent;

UINTERFACE(meta = (CannotImplementInterfaceInBlueprint))
class ULivreurInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Tout ce que le joueur peut viser et utiliser.
 *  - Touche E  : Interact (instantané)        -> GetInteractText / Interact
 *  - Clic gauche maintenu avec un outil      -> GetUseInfo / Use
 * Les fonctions Get* sont appelées des deux côtés (HUD client + validation serveur).
 * Interact et Use ne sont appelées que sur le serveur.
 */
class LIVREURMONTEUR_API ILivreurInteractable
{
	GENERATED_BODY()

public:
	/** Texte affiché (ex. "E : Prendre le carton"). Vide = pas d'interaction. */
	virtual FText GetInteractText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const { return FText::GetEmpty(); }

	/** Exécuté sur le serveur. */
	virtual void Interact(ALivreurCharacter* By, UPrimitiveComponent* Comp) {}

	/** Ligne d'information complémentaire (état d'un carton, progression d'un kit...). */
	virtual FText GetInfoText(const ALivreurCharacter* By, const UPrimitiveComponent* Comp) const { return FText::GetEmpty(); }

	/** Action maintenue au clic gauche avec l'outil en main. Retourne false si impossible. */
	virtual bool GetUseInfo(const ALivreurCharacter* By, ELivreurTool Tool, FText& OutText, float& OutDuration) const { return false; }

	/** Exécuté sur le serveur quand la jauge d'action est remplie. */
	virtual void Use(ALivreurCharacter* By, ELivreurTool Tool) {}

	/** true : l'action se fait par un mini-jeu d'adresse (dépend de l'outil) au lieu d'un simple maintien. */
	virtual bool UsesMiniGame() const { return false; }
};
