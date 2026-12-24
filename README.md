# Meubl'Express — Livreurs & Monteurs

Jeu 3D à la première personne (Unreal Engine 5.7, C++) sur le métier de **livreur et monteur de meubles**.
Chargez les cartons au dépôt, conduisez le camion chez le client, déballez, montez les meubles
avec les bons outils, placez-les là où le client les veut et faites signer le bon de livraison.
Jouable **en solo** ou **en multijoueur coopératif (2 à 4 joueurs)** : c'est un joueur qui héberge la partie
(listen server), aucun serveur dédié n'est nécessaire.

> ⚠️ Le projet a été écrit sans accès à Unreal Engine (environnement sans moteur) : il **n'a pas encore été
> compilé ni testé**. Attendez-vous à devoir corriger quelques erreurs de compilation lors du premier build.

---

## 1. Lancer le projet

1. Installez **Unreal Engine 5.7** (Epic Games Launcher) et **Visual Studio 2022** avec la charge de travail
   « Développement de jeux en C++ » (ou Rider).
2. Clic droit sur `LivreurMonteur.uproject` → **Generate Visual Studio project files**.
3. Ouvrez `LivreurMonteur.sln`, configuration **Development Editor / Win64**, puis **Build**.
4. Ouvrez `LivreurMonteur.uproject`. Le projet démarre sur la carte vide `/Engine/Maps/Entry` :
   **tout le monde (dépôt, rues, maisons, camion, meubles…) est généré par le code** au lancement.
   Appuyez sur **Play** (mode *Standalone Game* recommandé pour tester les menus et le réseau).

Aucun asset binaire n'est nécessaire : la géométrie utilise les formes de base du moteur
(`/Engine/BasicShapes`) colorées dynamiquement, et l'interface est faite en Slate.

### En cas d'erreur « LivreurMonteur could not be compiled »

Ce message de l'éditeur ne donne pas la cause. Pour voir la vraie erreur :

1. Vérifiez les prérequis : **Visual Studio 2022** (17.8 ou plus récent) avec la charge de travail
   **« Développement de jeux en C++ »**, les composants **MSVC v143**, un **Windows 10/11 SDK** et le
   **.NET Framework 4.8 / .NET 8** (installés par cette charge de travail).
2. Clic droit sur `LivreurMonteur.uproject` → **Generate Visual Studio project files**
   (si l'option manque : *Switch Unreal Engine version…* → choisir 5.7).
3. Ouvrez `LivreurMonteur.sln`, choisissez **Development Editor / Win64**, faites **Générer**.
   Les erreurs apparaissent dans la fenêtre **Sortie** / **Liste d'erreurs**.
4. Ou en ligne de commande (adapter le chemin du moteur) :

```bat
"C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" LivreurMonteurEditor Win64 Development -Project="%CD%\LivreurMonteur.uproject" -WaitMutex
```

Le journal complet se trouve aussi dans `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`.

**Packager le jeu** : *Platforms → Windows → Package Project*. `DefaultGame.ini` force déjà la cuisson
de `/Engine/BasicShapes` et de la carte `Entry`.

---

## 2. Commandes (AZERTY et QWERTY)

| Action | Touche |
|---|---|
| Se déplacer | ZQSD / WASD / flèches |
| Courir | Maj gauche |
| Sauter / frein à main (camion) | Espace |
| Interagir (prendre, poser, charger, monter dans le camion, parler au client, tableau des commandes) | E |
| Utiliser l'outil (maintenir) — sinon, même effet que E | Clic gauche |
| Pivoter l'objet porté | R ou clic droit |
| Outils : Mains, Cutter, Tournevis, Clé Allen, Marteau | 1–5 (rangée du haut AZERTY ou pavé numérique), molette |
| Aide | F1 ou H |
| Menu pause | Échap ou P |

En camion : ZQSD pour accélérer / freiner / tourner, E pour descendre.

### Manette (Xbox / PlayStation, branchée avant de lancer le jeu)

| Action | Manette Xbox | Manette PlayStation |
|---|---|---|
| Se déplacer / conduire | Stick gauche | Stick gauche |
| Regarder | Stick droit | Stick droit |
| Courir | L3 (clic stick gauche) | L3 |
| Sauter / frein à main | A | Croix |
| Interagir | X | Carré |
| Utiliser l'outil (maintenir) — sinon, interagir | RT | R2 |
| Pivoter l'objet porté | B ou LT | Rond ou L2 |
| Outil suivant / précédent | RB / LB ou croix droite / gauche | R1 / L1 |
| Mains / Cutter | Croix haut / bas | Croix haut / bas |
| Menu pause | Menu (Start) | Options |
| Aide | Vue (Back) | Partage / Create |

Dans les menus : stick gauche ou croix pour naviguer, A / Croix pour valider, B / Rond pour revenir.

Les invites à l'écran (actions, aide F1, barre d'outils) s'adaptent automatiquement au dernier appareil utilisé : touches clavier/souris ou boutons de la manette (noms Xbox).

---

## 3. Déroulement d'une livraison

1. **Dépôt** — Sur le tableau des commandes, choisissez un des 3 bons proposés (client, meubles,
   exigences, délai, rémunération).
2. **Préparation** — Les cartons apparaissent dans la zone de préparation. Portez-les (E) et chargez-les à
   l'arrière du camion (18 emplacements). Un meuble peut nécessiter plusieurs cartons.
3. **Livraison** — Montez côté conducteur (les autres joueurs peuvent monter côté passager) et suivez
   le **GPS** : minicarte orientée en bas à droite, itinéraire en cyan par les routes, consigne
   de virage et distance restante. Les chocs abîment les cartons !
4. **Déballage** — Une fois chez le client, déchargez les cartons et ouvrez-les **à l'intérieur de la propriété**
   (cutter : rapide ; à mains nues : lent).
5. **Montage** — Chaque meuble se monte étape par étape. Lisez la consigne et prenez le bon outil :
   - « vis cruciformes », « charnières » → **Tournevis**
   - « six pans », « hexagonal » → **Clé Allen**
   - « chevilles », « clous », « tapoter » → **Marteau**
   - « emboîter », « poser », « clipser » → **Mains**
   Un mauvais outil = une erreur comptée dans l'évaluation.
6. **Placement** — Portez le meuble monté sur un des contours au sol de la maison. Il s'aimante, sauf chez les
   clients *Maniaques* où la précision de placement est notée.
7. **Emballages et tri** — Chaque carton ouvert laisse **un tas de carton** (cartons aplatis) et **un tas de
   plastique** (film à bulles, sachet, polystyrène). Les clients *Propres* veulent qu'on reparte avec tout
   (rangez-les dans le camion). Au dépôt, deux grosses bennes : **bleue = CARTON**, **jaune = PLASTIQUE**.
   Bon tri : +5 € par tas (+15 € avec le dépôt au niveau max) ; erreur de tri : amende du même montant.
   Les bennes se remplissent à vue et sont vidées régulièrement.
8. **Signature** — Parlez au client (E) : il évalue votre travail (étoiles), vous paie, laisse éventuellement un
   pourboire, et votre réputation évolue. La réputation débloque des commandes mieux payées.

### Clients fidèles
- Chaque client a une adresse attitrée : il est toujours livré au même endroit.
- Un client satisfait (3 étoiles ou plus) peut repasser commande **le jour même ou un jour suivant**
  (une journée = 3 livraisons). Ses prochaines commandes sont listées sous le tableau du dépôt.
- Les commandes d'un client fidèle sont marquées « CLIENT FIDÈLE (n-ième commande) » et rapportent
  +5 % par commande précédente (25 % max). L'historique des clients est sauvegardé.

### Difficulté (choisie en lançant une partie solo ou hébergée)
| Mode | Délais | Dégâts / pénalités | Paie | XP |
|---|---|---|---|---|
| **Facile** | aucune limite de temps, pas de client « Ponctuel » | ÷2 | ×0,85 | ×1 |
| **Normal** | normaux | normaux | ×1 | ×1 |
| **Difficile** | ×0,75 | ×1,5 | ×1,3 | ×1,4 |

### Niveaux, déblocages et améliorations
- Chaque commande terminée rapporte de l'**XP** (selon les étoiles, la taille de la commande et la difficulté).
  Le niveau est sauvegardé par joueur (max 20) ; en multijoueur, l'équipe utilise le niveau du meilleur joueur.
- Monter de niveau **débloque de nouveaux meubles** (ex. commode au niv. 5, canapé au 6, armoire au 8,
  lit superposé au 10), des commandes **avec plus de meubles**, et **agrandit la ville** :
  nouveaux quartiers et clients aux niveaux **3, 6 et 9** (le GPS les inclut automatiquement).
- Au dépôt, **l'établi d'atelier** (mur Est) a 3 postes — visez-en un et appuyez sur E :
  - **Outils** : montage et déballage jusqu'à 2× plus rapides.
  - **Camion** : vitesse +30 % et carrosserie qui encaisse mieux les chocs.
  - **Dépôt** : bonus de paie, chargement automatique des cartons à l'acceptation, recyclage mieux payé.
  Chaque palier demande un niveau minimum et coûte de l'argent de l'équipe. Sur l'établi, des voyants verts
  indiquent les paliers achetés ; la maquette du camion prend la livrée du vrai camion.

### Améliorations visibles
Chaque palier change l'apparence en jeu (pour tous les joueurs) :
- **Outils** : poignées ergonomiques et clé en T → visseuse électrique, jeu de clés pliant, maillet →
  mallette de compétition (cutter à lame lumineuse, visseuse turbo, marteau titane).
- **Camion** : pare-buffle chromé, rétroviseurs, enjoliveurs → livrée Turbo rouge, gyrophares, échappements,
  jupes → livrée Prestige bleue, aileron, néons sous caisse.
- **Dépôt** : chariot élévateur, allées balisées, banderole → quai automatique avec tapis roulant et bras robot
  animés → toit solaire, enseigne Premium, drapeaux et plantes.

### Une ville vivante
Des habitants se promènent sur les trottoirs (certains avec leur chien qui aboie), d'autres se reposent sur
les bancs. Voitures, camionnettes et le bus de la ligne 7 circulent, s'arrêtent devant vous et klaxonnent si
vous bloquez la route. Bancs, jardinières, abribus, un square avec fontaine et des oiseaux complètent le décor.
Chaque nouveau quartier débloqué arrive avec ses habitants et sa circulation. (Ces éléments sont décoratifs :
ils ne bloquent pas le camion.)

### Style low poly
Tout le décor est en style low poly : sphères, cylindres et cônes sont remplacés à l'exécution par des
versions à facettes (ombrage plat) générées par le code, avec une palette plus vive et une lumière chaude.
Sapins à étages, feuillus en grappes (quelques-uns aux couleurs d'automne), rochers et buissons à facettes,
nuages qui dérivent et montagnes enneigées à l'horizon. Le bon de livraison affiche de vraies étoiles dorées
qui apparaissent une à une (demi-étoiles comprises).

### Embellissements
- Lumière de fin d'après-midi : soleil plus chaud et rasant, ombres adoucies, rayons de soleil, brume bleutée
  à l'horizon, ciel qui renvoie le vert de la prairie.
- Étalonnage de l'image : couleurs plus franches, léger contraste, halo lumineux, coins légèrement assombris,
  ombres de contact plus marquées.
- Prairie : nuances d'herbe au sol, touffes d'herbe et fleurs sauvages ; bouleaux, buissons à baies rouges.
- Maisons : clôtures blanches autour des jardins, encadrements et appuis de fenêtres, jardinières fleuries,
  cheminées, seuils et paillassons, buissons en façade ; climatiseurs sur les toits des bureaux.
- Nuages plus nombreux, plus ronds, avec un ventre gris.

### Nouveau design
- **Menus** : panneaux bleu nuit aux coins arrondis avec liseré orange. En-tête avec pastille « ME »,
  titre sur deux lignes et barre d'accent. Boutons arrondis qui s'éclairent au survol et au focus manette,
  pastilles de couleur arrondies.
- **HUD** : même palette, avec fond bleu nuit, ombre portée et liseré orange sur les panneaux.
- **Personnage** : silhouette arrondie (torse ovale, bras et jambes cylindriques, chaussures de sécurité).
  Grands yeux de dessin animé, nez, oreilles, cou, col et salopette de livreur à bretelles. Dans le menu,
  il se tient sur un podium.
- **Camion** :
  - avant : pare-chocs arrondi, calandre à lamelles, phares ronds, clignotants, visière ;
  - côtés : garde-boue, moyeux, marchepieds, arêtes de toit arrondies, bandes aux couleurs de la marque ;
  - arrière : feux arrière ; plaques d'immatriculation à l'avant et à l'arrière.
- **Dépôt** : bardage à nervures, bandeau bleu nuit, socle, bord de toit orange, lanterneaux et aérateurs.
  À l'entrée, bandes de sécurité jaunes et noires, appliques lumineuses et jardinières fleuries.

### Performances
- **Un matériau par couleur** pour tout le jeu (au lieu d'un par pièce).
- **Décor regroupé en instances** : les pièces immobiles de même forme et de même couleur (ville, maisons,
  dépôt) sont fusionnées. Des milliers d'appels de dessin deviennent quelques centaines.
- Petits détails sans ombre et masqués au loin (herbe, fleurs, clôtures, oiseaux).
- Animations coupées hors de l'écran (client, tapis roulant, drapeaux) ; habitants, voitures et oiseaux
  éloignés mis à jour moins souvent.
- Recherche des joueurs et camions faite une seule fois par image pour toute l'ambiance.
- HUD : objectif et état des meubles mis en cache au lieu d'être recalculés à chaque image.
- Textes 3D reconstruits seulement quand ils changent ; formes et matériau de base chargés une seule fois.
- Distances d'affichage : détails du visage jusqu'à 25 m, petites pièces jusqu'à 70 m, passants
  jusqu'à 150 m, véhicules jusqu'à 220 m. Les textes 3D disparaissent quand ils sont illisibles.
- Toutes les très petites pièces (voyants, fleurs, boutons, détails du visage) sans ombre.
- Joueurs distants, passants et oiseaux animés seulement à l'écran ; maisons sans client et tableau des
  commandes (2 mises à jour par seconde) ne consomment presque plus rien.
- Sons 3D hors de portée d'écoute jamais créés.
- Réseau : emplacements de meubles répliqués 2 fois par seconde, et immédiatement quand ils changent.
- Au premier lancement du jeu, un test rapide du PC choisit automatiquement la qualité graphique adaptée.
- En qualité Basse ou Moyenne, il y a moins de passants et moins de touffes d'herbe et de fleurs.
- Menu pause : **Qualité graphique** (Basse / Moyenne / Haute / Épique) et **limite d'images par seconde**
  (30 / 60 / 120 / illimité), enregistrées pour les prochaines parties.

### Confort
- L'objet porté devient **semi-transparent** pour voir où le poser.
- **Musiques et sons** générés par le jeu (outils, moteur, chocs, livraisons, montée de niveau…).
  Volume musique / effets réglable dans le menu pause.

### Exigences des clients
- **Ponctuel** : livrer avant la fin du délai.
- **Soigneux** : aucun carton abîmé.
- **Perfectionniste** : aucune erreur d'outil.
- **Maniaque** : placement précis, pas d'aimantation.
- **Propre** : aucun emballage laissé sur place.

### Les clients (noms en jeux de mots)
Particuliers : Jean Bon, Alex Térieur, Alain Térieur, Sophie Stiquée, Lara Leuse, Jean Némar, Annie Versaire,
Gérard Menvussa, Sarah Croche, Paul Ochon, Thérèse Ponsable, Agathe Zeblouse, Jacques Célère, Sam Suffit,
Guy Tare, Djamal Partout…
Entreprises : Assis-Stance & Cie, Start-Upé SAS, Open Space Odyssée, Cabinet Dent-Cœur, Avocats Vocaux &
Associés, Compta Bilité SARL, Agence Immo Bile, La Boîte à Meeting, Perfection & Fils.

Meubles : chaise ASSIZ, table TABLO RASA, bibliothèque LIVR'ÉTAGÈRE, bureau BURÔ KRATT, lit DODO EXPRESS,
armoire PENDERIE LAURETTE, canapé MOELLEUX-TOI, table basse BASSE BESOIN, lampadaire LUMI ÈRE,
fauteuil PIVOTTE, table de réunion MEETING MAXIMUS, caisson CLASS'AIR, commode TIROIR-CAISSE,
poste de travail ANGLE DROIT, lits superposés DODO DUO.

---

## 4. Personnalisation du personnage

Menu principal → **Personnaliser mon personnage** : nom, **genre (homme / femme)**, couleur de peau,
**coiffure** (rasé, court, mi-long, long, queue de cheval, chignon, bouclé, crête), **couleur des cheveux**,
**couleur des yeux**, tenue, pantalon, couvre-chef (casquette, bonnet, casque de chantier, chapeau…),
accessoire (lunettes, moustache…), silhouette. Le genre change la silhouette (épaules, taille, hanches) et le
visage (sourcils, yeux, bouche) ; les PNJ (clients, passants) ont eux aussi un genre et une coiffure.
Aperçu en direct ; le profil est sauvegardé localement et répliqué aux autres joueurs en multijoueur.

---

### Poids du jeu empaqueté
Le jeu n'a aucun asset : tout est généré par le code. Le poids vient donc du moteur, et les réglages
de `Config/` le réduisent au minimum :
- compression Oodle Kraken au niveau « distribution », shaders partagés entre matériaux ;
- un seul jeu de shaders (DirectX 12, Shader Model 6) au lieu de trois (DX12 + DX11 + Vulkan) ;
- pas de shaders d'éclairage précalculé, de Nanite ni de lancer de rayons matériel (le jeu ne s'en sert pas) ;
- rien d'inutile dans le dossier : contenu de l'éditeur, vidéos, symboles de débogage (.pdb), outil de
  rapport de plantage, installeur des prérequis ;
- données de langue limitées aux langues européennes.

Conséquences :
- la carte graphique doit gérer DirectX 12 (GeForce GTX 900 / Radeon RX 400 / Intel UHD 600 ou plus récentes).
  Pour une très vieille carte, rajoutez `+D3D11TargetedShaderFormats=PCD3D_SM5` dans `DefaultEngine.ini`
  (le jeu grossit alors un peu) ;
- s'il manque une DLL `MSVCP140` / `VCRUNTIME140` au lancement, installez le
  « Redistribuable Visual C++ 2015-2022 x64 » de Microsoft ;
- le premier empaquetage après ce changement recompile tous les shaders (c'est plus long, une seule fois).

## 5. Multijoueur (hébergé par les joueurs)

- **Héberger** : menu principal → *Héberger une partie* → nom de la partie, nombre de joueurs (2–4) → *Lancer*.
  L'hôte joue et sert de serveur (listen server). Sa carrière (argent, réputation) est celle de la partie.
- **Rejoindre en LAN** : *Rejoindre* → *Rechercher en réseau local* → choisissez la partie.
- **Rejoindre par IP** : entrez l'adresse IP de l'hôte (port **7777 UDP** ajouté automatiquement).
  Pour jouer par Internet, l'hôte doit rediriger le port **7777 UDP** sur sa box vers son PC
  (ou utiliser un VPN type LAN virtuel).
- **Steam (optionnel)** : activez le plugin `OnlineSubsystemSteam` dans `LivreurMonteur.uproject` et, dans
  `Config/DefaultEngine.ini`, remplacez `DefaultPlatformService=Null` par `DefaultPlatformService=Steam`
  en ajoutant la section `[OnlineSubsystemSteam]` (`bEnabled=true`, `SteamDevAppId=480` pour les tests).
  La recherche de parties passe alors par Steam.

---

## 6. Utiliser des assets gratuits de Fab.com (Licence standard)

Le jeu fonctionne sans aucun asset, mais vous pouvez l'embellir avec des packs **gratuits** de
[fab.com](https://www.fab.com) publiés sous la **Licence standard** (*Standard License*, autorisée pour un
jeu commercial). Le site n'était pas accessible depuis l'environnement où ce code a été écrit : aucun pack
n'est donc inclus et c'est à vous de choisir. Pour chaque pack, vérifiez sur sa page : prix **0 €** /
« Free » et licence **Standard** (pas « Personal » ni « Editorial »).

Où les brancher (tout passe par des fonctions centralisées, donc un seul endroit à modifier) :

| Élément | Fichier / fonction |
|---|---|
| Matériau de base de toutes les formes | `LivreurStatics.cpp` → `GetBaseMaterial()` (paramètre vectoriel `Color`) |
| Maillages des formes | `LivreurStatics.cpp` → `GetShapeMesh()` |
| Meubles (pièces, dimensions, étapes) | `LivreurData.cpp` → tableau des `FFurnitureDef` |
| Personnage | `LivreurMannequin.cpp` (mannequin procédural ; remplaçable par un Skeletal Mesh dans `ALivreurCharacter`) |
| Camion | `DeliveryTruck.cpp` → construction visuelle |
| Maisons, dépôt, décor | `ClientHouse.cpp`, `DepotActor.cpp`, `LivreurWorldBuilder.cpp` |

Pensez à ajouter les dossiers des packs utilisés dans `DirectoriesToAlwaysCook` (`Config/DefaultGame.ini`)
si vous les chargez par chemin dans le code.

---

## 7. Modifier le jeu en Blueprints

Le cœur du jeu est en C++, mais tout est ouvert aux Blueprints : tu peux régler, décorer et
ajouter des comportements sans toucher au code.

### Créer les Blueprints (une seule fois)
1. Ouvre le projet dans l'éditeur (les plugins *Python Editor Script Plugin* et
   *Editor Scripting Utilities* sont activés par le `.uproject`).
2. Menu **Outils → Exécuter un script Python…** (*Tools → Execute Python Script…*), choisis
   `Scripts/CreerBlueprints.py`.
3. Le dossier `Content/Blueprints` contient alors un Blueprint par classe du jeu. Le jeu les utilise
   automatiquement au lancement. Supprime un Blueprint pour revenir à la version C++.

Le script ne remplace jamais un Blueprint qui existe déjà, tu peux le relancer sans risque.

| Blueprint | Remplace | Exemples de choses à modifier |
|---|---|---|
| `BP_ModeDeJeu` | `LivreurGameMode` | Multiplicateurs de paie / XP / délais, argent de départ, classes utilisées, événements |
| `BP_EtatPartie` / `BP_EtatJoueur` | `LivreurGameState` / `LivreurPlayerState` | Lire l'argent, la réputation, le niveau, l'XP… |
| `BP_ControleurJoueur` / `BP_HUD` | Contrôleur / HUD | Ajouter un widget UMG, des touches |
| `BP_Personnage` | `LivreurCharacter` | Vitesse de marche / course, distance d'interaction |
| `BP_Camion` | `DeliveryTruck` | Vitesse max, accélération, freinage, braquage, seuil de choc |
| `BP_Depot`, `BP_TableauCommandes`, `BP_Etabli`, `BP_BenneTri` | Lieux du dépôt | Ajouter des décors, des sons, des lumières |
| `BP_Ville`, `BP_MaisonClient` | Décor et maisons | Ajouter des objets (assets Fab) |
| `BP_Carton`, `BP_Meuble`, `BP_Emballages`, `BP_Emplacement` | Objets de jeu | Effets, sons, décorations |

### Événements disponibles dans `BP_ModeDeJeu`
(clic droit dans le graphe → *Add Event*) : `BP_OnContractAccepted`, `BP_OnCartonUnboxed`,
`BP_OnAssemblyStep`, `BP_OnContractCompleted`, `BP_OnMoneyChanged`, `BP_OnUpgradeBought`,
`BP_OnTeamLevelUp`, `BP_OnTruckImpact`. Ils s'exécutent sur le serveur (l'hôte).

Fonctions appelables : `Add Money`, `Notify All`, `Client Says`, `Abandon Contract`, `Reset Truck`,
`Buy Upgrade`, `Get Active House`, `Get Truck`.

### Bibliothèque « Meubl'Express »
Dans n'importe quel Blueprint, cherche la catégorie **Meubl'Express** :
- **Formes** : `Add Shape` (ajoute une forme low poly colorée à un acteur), `Set Shape Color`, `Color From RGB` ;
- **Sons** : `Play Game Sound`, `Play Game Sound For All` ;
- **Partie** : `Add Team Money`, `Notify All Players`, `Get Team Money`, `Get Team Level`, `Get Upgrade Tier` ;
- **Données** : `Format Money`, noms des meubles, des clients, des outils et des améliorations.

Les Blueprints de `Content/Blueprints` sont inclus automatiquement à l'empaquetage.

---

## 8. Architecture du code (`Source/LivreurMonteur`)

| Fichier | Rôle |
|---|---|
| `LivreurGameInstance` | Profil, sauvegardes, sessions (héberger / rechercher / rejoindre), retour menu |
| `LivreurMenuGameMode` / `LivreurMenuPlayerController` / `SLivreurMainMenu` | Menu principal en 3D avec aperçu du personnage |
| `LivreurGameMode` | Génération du monde, commandes, déballage, montage, évaluation des clients, paie (serveur) |
| `LivreurGameState` / `LivreurPlayerState` | Argent, réputation, commandes actives, apparence répliquée |
| `LivreurCharacter` | Vue FPS, porter / poser / pivoter, outils, conduite, RPC serveur |
| `LivreurPlayerController` / `SLivreurPauseMenu` | Entrées Enhanced Input créées par code, menu pause |
| `LivreurHUD` | Viseur, invites, barre de progression, outils, bon de commande, GPS, notifications, bilan |
| `DeliveryTruck` | Camion conduisible (arcade, simulé par le conducteur et synchronisé), 18 emplacements de cargaison |
| `CartonActor`, `FurnitureActor`, `PackagingActor`, `PlacementMarker` | Objets du métier |
| `ClientHouse`, `DepotActor`, `OrderBoard`, `Dumpster` (bennes de tri), `LivreurWorldBuilder` | Lieux et décor procéduraux |
| `LivreurData` | Catalogue des meubles, clients, maisons, palettes, disposition du dépôt, routes, règles de progression et de difficulté |
| `LivreurGPS` | Itinéraire sur le réseau routier (Dijkstra) et consignes de virage |
| `LivreurAudio` | Sons et musiques synthétisés par code (`USoundWaveProcedural`), volumes |
| `LivreurAmbience` | Piétons, chiens, circulation, bus et oiseaux (décor animé, simulé localement) |
| `Workbench` | Etabli d'atelier : achat des améliorations Outils / Camion / Dépôt (3 postes) |
| `LivreurBlueprints` | Détection des Blueprints de `Content/Blueprints` + bibliothèque de fonctions Blueprint « Meubl'Express » |

Limites connues : le code n'a pas été compilé ; l'équilibrage (prix, délais, vitesse du camion) est à ajuster
en jouant ; les graphismes sont volontairement simples tant qu'aucun pack Fab n'est intégré.
