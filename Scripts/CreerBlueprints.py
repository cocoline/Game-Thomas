# -*- coding: utf-8 -*-
"""
Meubl'Express - création des classes Blueprint du jeu.

À lancer UNE fois dans l'éditeur Unreal :
    Outils (Tools) > Exécuter un script Python... (Execute Python Script...)
    puis choisir ce fichier.

Le script crée dans Content/Blueprints un Blueprint enfant pour chaque classe
C++ du jeu. Le jeu les détecte tout seul au lancement : tout ce que tu modifies
dans ces Blueprints (réglages, couleurs, événements, composants ajoutés...)
est pris en compte en jeu. Les Blueprints déjà présents ne sont jamais écrasés,
tu peux donc relancer le script sans risque.
"""
import unreal

DOSSIER = "/Game/Blueprints"

# Nom du Blueprint -> classe C++ parente (module LivreurMonteur)
BLUEPRINTS = [
    ("BP_ModeDeJeu", "LivreurGameMode"),
    ("BP_EtatPartie", "LivreurGameState"),
    ("BP_EtatJoueur", "LivreurPlayerState"),
    ("BP_ControleurJoueur", "LivreurPlayerController"),
    ("BP_HUD", "LivreurHUD"),
    ("BP_Personnage", "LivreurCharacter"),
    ("BP_Camion", "DeliveryTruck"),
    ("BP_Depot", "DepotActor"),
    ("BP_TableauCommandes", "OrderBoard"),
    ("BP_Etabli", "Workbench"),
    ("BP_BenneTri", "Dumpster"),
    ("BP_Ville", "LivreurWorldBuilder"),
    ("BP_MaisonClient", "ClientHouse"),
    ("BP_Carton", "CartonActor"),
    ("BP_Meuble", "FurnitureActor"),
    ("BP_Emballages", "PackagingActor"),
    ("BP_Emplacement", "PlacementMarker"),
]


def creer_blueprint(nom, classe):
    chemin = DOSSIER + "/" + nom
    if unreal.EditorAssetLibrary.does_asset_exist(chemin):
        unreal.log("[Meubl'Express] " + nom + " existe deja, conserve.")
        return False
    parent = unreal.load_class(None, "/Script/LivreurMonteur." + classe)
    if parent is None:
        unreal.log_error("[Meubl'Express] Classe C++ introuvable : " + classe +
                         " (le projet est-il bien compile ?)")
        return False
    usine = unreal.BlueprintFactory()
    usine.set_editor_property("parent_class", parent)
    outils = unreal.AssetToolsHelpers.get_asset_tools()
    bp = outils.create_asset(nom, DOSSIER, unreal.Blueprint, usine)
    if bp is None:
        unreal.log_error("[Meubl'Express] Echec de creation de " + nom)
        return False
    if hasattr(unreal, "BlueprintEditorLibrary"):
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    unreal.EditorAssetLibrary.save_loaded_asset(bp)
    unreal.log("[Meubl'Express] Cree : " + chemin + " (parent " + classe + ")")
    return True


def main():
    if not unreal.EditorAssetLibrary.does_directory_exist(DOSSIER):
        unreal.EditorAssetLibrary.make_directory(DOSSIER)
    crees = 0
    for nom, classe in BLUEPRINTS:
        if creer_blueprint(nom, classe):
            crees += 1
    unreal.log("[Meubl'Express] Termine : %d Blueprint(s) cree(s) dans %s." % (crees, DOSSIER))


main()
