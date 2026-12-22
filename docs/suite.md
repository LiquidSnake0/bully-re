# Ce qui vient après

Liste tenue à jour à chaque séance : le premier point ouvert est le prochain
chantier. Un point fini passe en bas, avec son commit.

## Ouvert

1. **Lua** (`docs/lua.md`) : la VM 5.0.2 est embarquée, les 515 scripts se
   chargent, et `build/outils/lancer_lua` fait tourner `main.lua` et `gamemain` avec
   leurs threads, image par image, sans erreur. La liste des missions est un
   arbre d'actions (`docs/missions.md`, `tools/missions.py`) et la primitive de
   lancement est `ForceStartMission(nom)`. `ForceStartMission` est branché dans
   `lancer_lua` (`--mission 1_01`) : `1_01` tourne jusqu'à la création des
   personnages (`PedCreatePoint`, docs/missions.md). `POINTLIST`, `PATH` et `TRIGGER` sont réelles depuis `DATLoad`. Les piétons sont un pool
   (`PedCreatePoint` & co réels) ; `1_01` attend le joueur dans `_1_01_BULLYTRIG`. `--entrer`,
   `--aller` et `--zone` jouent le joueur, et les globales de script valent nil comme dans
   le jeu (`src/core/LuaApi`) : **`1_01` se termine réussie**. Les piétons marchent, courent et se battent
   (`CScriptPedPool::Avancer`). `MODELENUM` est lue. Suite : les cinématiques et les attentes, qui démarre `1_01` à la nouvelle partie, puis brancher les fonctions que
   `gamemain` appelle (zones, effets, joueur) en remplaçant les bouchons. Les zones sont faites
   (`src/core/AreaManager`, docs/zones.md) : le changement de zone est joué comme `FUN_00416e30`,
   les scripts de zone (`MainMap.lua`, `SchoolHallways.lua`) sont chargés pour de vrai. Les fichiers
   des cinématiques sont lus et `lancer_lua` les joue (docs/cinematiques.md : `1-1-1` dure 61,7 s
   dans `MissionSetup` de `1_01`, `--sans-cinematiques` pour les sauter). Les conditions `MissionCond`,
   `TimeCond`, `ConditionFalse` sont lues : `1_02` s'enchaîne après `1_01`. Les portes `DT_` passent (`--porte`). Le contrôleur descend dans l'arbre de `PedSetActionTree` (docs/cat.md) et la leçon de parade de `1_02` passe avec `--jouer`.
   Les conditions des nœuds sont jugées (docs/cat.md : `ConditionGroup` par la seconde table de renvois, `WeaponEquiped`,
   `ActionRequest`, `ActionNodePlayTime`, `TargetPlaying`, `LuaCond`) et le contrôleur redescend quand le nœud joué finit ;
   dans `1_02`, la parade, la séquence X, la prise et sa charge passent (`--jouer`, `--demander`, `--sequence`).
   Les passages viennent des pistes (docs/cat.md : `Opportunity`, loquet, `Sequence`, `PlayOnTarget`) ; la leçon de
   prise se termine (le bully joue `PushFwd/RCV`). Les coups portent (docs/cat.md, « Les coups ») : pistes `Collision`,
   réaction par `HitTree` (`ConditionFlag`, `MePlaying`), `Sequence` hors de l'arbre posé, fin des animations
   (`MAINPED.HXD`) ; la leçon des coups au sol passe (`GroundHitHeavy`) et `1_02` affiche `1_02_FightMsg`.
   Les coups blessent (docs/cat.md, « Les dégâts, la santé et l'humiliation ») : un `Execute` ajoute ses pistes au
   contrôleur (pas de contrôleur secondaire), `DamageHandle`, `SetHealth`, `SetPedFlags`, `SetTargetAsGrappleTarget`,
   les piétons ont leur entrée de `pedstats.dat` ; dans `1_02`, le bully se relève, onze jabs le mènent à 5 points et
   la mission affiche `1_02_HumiliateHim` (82,1 s).
   L'humiliation se joue (docs/cat.md, « L'humiliation ») : le groupe d'humiliation (+0xd44), les conditions propres des
   `Opportunity`, les groupes d'animations, la parole retenue, `TargetRelativePosition`, `FaceTarget`,
   `SeekEntityPosition`, `PedFlags` jugée : **`1_02` se termine réussie à 119,13 s** (la vraie `5-8_NoogieSpit`, puis
   `F_SetupRussellFight`).
   L'arbre de l'IA est joué (docs/cat.md, « Les arbres de l'IA ») : `PedSetAITree`, la file des objectifs, dix-huit
   conditions, `ManageTargets`, `CombatLoco`, `ActionNodeRequest`, `spawn`, `ClearCurrentObjective`, `FleeObjective`, la
   règle de l'octet +8 ; `1_02` reste réussie (119,03 s).
   Les références montées et la pile du contexte sont lues (docs/cat.md, « Les références montées ») ; `LuaCond` appelle dans
   l'espace de noms de la mission : le bully attaque pendant la leçon de parade. `1_02` reste réussie (119,03 s).
   Les conditions de la parade, des armes, du social, des caméras, du HUD et des manettes sont lues (docs/cat.md, « Les
   conditions lues le 27.10.2026 ») ; la vitesse de `CombatLoco` vient du pas (`FUN_00625970`). `1_02` reste réussie (119,03 s).
   La course de `RunStart` est établie (il n'y en a pas : le pas de `CombatLoco` est le mode 10 sous le petit rayon) ; les entrées
   vidées (`FUN_005f38e0`), la vitesse de la navigation (`FUN_005e4a60`), les quatre sous-états de `CombatLoco` et l'arrêt au petit
   rayon sont recréés ; le bully pare (le bouton 12 de son IA, `Defence/Block`, `HitTree/Standing/BlockHits`), une `Opportunity` prise
   fait finir son nœud même sans nœud visé ; `ActionRequest` lit le bouton brut (`FUN_005fd570`) ; huit conditions de plus (armes,
   conversation, missions, tenues, `AttackerConditionGroup`). `1_02` est réussie à 121,94 s (quinze jabs, docs/missions.md).
   La mort passe par la piste `Death`, `1_02` n'a plus de condition jugée -1 (`MissionUnlocked` ; `HitTime` vaut -1 sans coup), la vue
   des piétons et `DamageTarget` sont lues ; `1_03` démarre (la piste `FollowPath`, docs/missions.md). `1_02` reste réussie à 121,94 s.
   Le 02.11, `1_03` va jusqu'au garage : la poursuite jouée (`--suivre`, `--viser`), le coup reçu qui prévient les scripts
   (`RegisterPedEventHandler`), `PedSetPosPoint`, `PedFaceObject(Now)`, `PedClearObjectives`, `PedAttackPlayer`, les actions des
   nœuds de trajet, les drapeaux et les stats, les attitudes, le choix d'une cible par l'IA (docs/missions.md, « 1_03 »).
   Le 03.11, le bully 5 de `1_03` frappe par son arbre : les arbres du modèle posés à la création (`FUN_00484d10`), 26 classes de
   `AI.act`, `stat` et son tirage, les dés des contextes, les droits d'attaque, les jetons de combat et les piétons proches
   (`FUN_00486e40`, `FUN_0047d1d0`). `1_02` est réussie à 124,97 s (dix-huit jabs, docs/missions.md).
   Le 04.11, **`1_03` se termine réussie à 148,90 s** (docs/missions.md, « La riposte ») : les événements des déclencheurs
   (`RegisterTriggerEventHandler`, `FUN_006d6f60`), la piste `Script` (`FUN_006851a0`), les arbres du joueur, `PlayerSetControl`,
   la laisse, `PedIgnoreStimuli`, l'état des portes, `IsSocializingWithPlayer` et `TargetedByPlayer`. `1_02` reste réussie à 124,97 s.
   Le 05.11, **`1_04` se termine réussie à 81,05 s** (docs/missions.md, « 1_04 ») : `PedGetOffsetInWorldCoords`, les armes (les types
   ObjectButes de `Global_Weapons.cat`, l'inventaire de `ms_pPool654`, l'arme en main par `Weapons/SelectActions`, le HUD des armes, onze
   conditions), les projectiles (`WeaponFire`, la bille, la brique, les marques), les objets cassables (les entrées spec des `.ipb`,
   `RegisterHashEventHandler`), les arbres des objets diffusés (`pxTree.cat`), les gestionnaires globaux, les ramassages ; `1_03` finit
   aussi aux briques, Davis touché de loin (148,04 s), et `1_02` par son vrai chemin (`PedGetWhoHitMeLast`, `_1_02_RUSSELTEASE`, 132,92 s).
   Le 06.11, **`1_05` va jusqu'à sa troisième étape, le casier d'Algie** (docs/missions.md, « 1_05 ») : les rondes des préfets (`src/peds/Patrouilles`,
   `AreaDisablePatrolPath`), `PedIsHit`, le groupe des alliés (`PedRecruitAlly`, `PedDismissAlly`, huit conditions), la piste `TetherLoco`,
   les alliés qui passent les portes avec le joueur (`FUN_0048b970`), `PedSetMissionCritical`, `PedFindInAreaXYZ`,
   `SoundStopCurrentSpeechEvent`, `PedRestrictToTrigger`, `PedSetInfiniteSprint` : la première étape, l'école, la cabine, l'embuscade,
   la chasse d'eau, le lavabo ; `F_Stage3` à 154,18 s.
   Le 06.11 (séance 2), **`1_05` se termine réussie à 185,20 s** (docs/missions.md, « 1_05 ») : les objets animés des déclencheurs
   (`src/objects/ObjetsAnimes` : leur création pour la zone visible, `FUN_00416540`, leur fiche PropButes, `PAnimExists`,
   `PAnimSetActionNode`, leurs drapeaux, leur contrôleur et les pistes `PropFlags`, `PropSetPedAction`), `TargetProp` et le relevé des
   objets proches, les pistes `Sync` et `PropInteract`, l'écran de fin (`MinigameSetCompletion`, `MinigameIsShowingCompletion` : `1_04`
   finit maintenant à 82,53 s), les objectifs de mission, `PlayOnTarget` qui attend sa cible ; `1_06_01` démarre par le nœud `Run` de sa
   mission (`F_SetStage`) ; les portes animées (`PAnimOpenDoor`, `PAnimCloseDoor`, les portes nommées par leur objet).
   Le 06.11 (séance 3), **`1_06_01` se termine réussie à 61,81 s** (docs/missions.md, « 1_06_01 ») : le gestionnaire des collectibles
   (`src/objects/Collectibles`, colctbls.dat), les objets du joueur (`ItemGetCurrentNum`, `ItemSetCurrentNum`), les ramassages dans src
   (`src/objects/Ramassages`), les collectibles des placements changés en ramassages par la population, la prise au contact
   (`FUN_00445710`, `FUN_00444ac0`), `ObjectRemovePickupsInTrigger`, l'historique des boutons (`src/hud/ButtonHistory` et la piste
   `ActionRegisterButtonHistory`) : le joueur prend le transistor, le donne au clochard et réussit la leçon du coup chargé ; `1_07`
   passe `PAnimRequest`.
   Le 06.11 (séance 4), **`1_07` va jusqu'à la porte du garage** (docs/missions.md, « 1_07 ») : `PAnimCreate` (les objets animés des
   missions : dans `1_01` la grille de l'école, dans `1_03` les portes du garage et les tonneaux de Davis ont maintenant leur objet),
   `PedFindInAreaObject`, `CreatePersistentEntity` et `DeletePersistentEntity`, les marqueurs du radar (`src/hud/Marqueurs` :
   `AddBlipForChar`, `BlipAddPoint`, `BlipAddXYZ`, `BlipRemove`) ; le joueur rejoint Bucky, bat les quatre bullies et ouvre la porte.
   Le 06.11 (séance 5), **`1_07` se termine réussie à 151,47 s** (docs/missions.md, « 1_07 ») : `PropTargetInteractive` (Bucky se
   sert de la caisse à outils), `PickupCreateFromPed`, `PedHasAlly`, `PedIsModel`, `PlayerUnequip`, `PlayerSetPosSimple`,
   `PlayerFaceHeadingNow`, `PAnimDelete`, la cible par genre de `FaceTarget` et `SeekEntityPosition` (`FUN_00477ab0`), la barre de santé
   secondaire (`src/hud/BarreSante.h`), `PedMakeMissionChar` et `PedStopSocializing` ; le joueur entre dans `_1_07_FIGHTTRIGGER`, bat la
   seconde vague, va à `_1_07_PLYRDOOR`, et la mission joue le clochard, le don de la planche et l'écran `M_PASS`.
   Le 06.11 (séance 6), **la suite des armes commence** : la charge de l'arme (`CChargeArme` : `WeaponSetCharge`, `WeaponIncrementCharge`,
   la charge lue par `WeaponFire` et vidée après le tir), les drapeaux des armes (`SetWeaponFlags`, `WeaponFlags`, `PedSetWeaponFlag`), la
   minuterie de mission dans src (`src/hud/MinuterieMission.h` : `MissionTimerStartFixed`, `MissionTimerPause`) et `FaceTarget` des
   contrôleurs de l'IA par `FUN_00477ab0` ; les sept missions restent réussies.
   Le 07.11 (séance 1), avec les six commits de la veille au soir, elle continue : le pas du contrôleur d'actions, la manette qui
   tient un bouton (`--tenir`, la feuille `Charge` jouée pour de vrai dans `1_04`), les réglages et les dégâts du tir, l'objet arme,
   `AttackTimerReset`, `HasRangedWeapon`, `DetectProjectile` et `DetectGrenade` sur les projectiles de l'outil, et le haut du corps du
   joueur en contrôleurs à part (le bouton 8 tenu seul fait partir la première bille de `1_04`) ; les sept missions restent réussies.
   Le 07.11 (séance 2) : `IsPlayerFatigued`, l'avance sur une cible qui bouge (`FUN_0065ecb0`), la table des projectiles (32 places,
   leur vie, `AreaClearAllProjectiles` par modèle) et **les entités qui suivent un trajet** : le PathReference, le gestionnaire
   0xd13730, `PAnimFollowPath`, `PAnimStopFollowPath`, `PAnimSetPathFollowSpeed`, `PAnimGetPathFollowSpeed`, `PAnimFollowPathReset` et
   le rappel des nœuds atteints ; la grille fermée du magasin (`SCStoreGte_Closed`) est posée au départ de son trajet dans `1_01`, `1_02` et `1_05`, et sa vitesse de -1,2 ne la fait pas bouger ; les sept missions restent réussies.
   Le 07.11 (séance 3), **`AreaClearAllPeds` est branchée** : elle détruit les trois joueurs de foot rendus à la population dans
   `1_04`, `1_05`, `1_06_01` et `1_07`, les poignées des piétons créés ensuite baissent de 3, et les commandes de `1_04` et `1_05`
   sont refaites (`1_05` finit à 194,30 s) ; avec elle `PedClearHitRecord`, `PedSetMinEngage` et la condition `EngageDistance`, la
   visée automatique du joueur (`WeaponPlayerFireAutoTarget`) et les décalages de visée de `WeaponFire` (`FUN_00662760`).
   Le 09.11 (séance 1), **la visée du joueur est refaite en entier** (`FUN_00662a40`) : les destinations forcées (`PedSetProjDest`), la
   source de la cible (l'octet +0x31 et l'objet visé +0x438, le joueur et ses quatre conditions, +0x54c, la cible du composant de visée
   et son repli `FUN_004d7630`), le bouton 10 de la manette (`FUN_007386f0`, `FUN_0050c730`, `src/core/Manette.h`), le point devant le
   tireur sans cible (`FUN_0065ea50`), le point et l'imprécision sur une entité qui n'est pas un piéton (`FUN_006626a0`, `FUN_0065eb40`,
   `FUN_004d5cd0`) et `PedTargetPAnim` ; avec elle la vie d'un projectile (`FUN_004d4c40`, `PedSetProjectileLifetime`), son test
   d'eau (`FUN_006d48d0`) et la mort d'une piste spawn au contrôleur vide (`FUN_005f72e0`) ; les sept missions restent réussies, à
   l'identique. Le haut du corps du lance-pierre ne repart pas encore au bouton suivant : la feuille `AimOut/default` ne finit pas.
   Le 11.11 (séance 1), le haut du corps du lance-pierre repart : ce n'était pas une durée manquante (`C_PLAYER\SLNG_2IDLE_T` est dans
   MAINPED.HXD, 0,3333 s) mais le contrôleur d'actions qui ne se vidait pas à la fin d'un nœud sans suite (`FUN_005f49a0`) et la durée
   d'un nœud qui comptait les pistes sans l'octet +8 (`FUN_005f4230`). `1_04` casse ses trois vitres au seul bouton 8 (`e104b.sh` :
   17,56 s, 19,54 s et 21,55 s) et finit à 82,53 s ; `1_05` finit à 180,31 s et `1_07` à 150,88 s (les nœuds de coups reçus finissent
   avec leur animation retenante). Avec lui le choc d'un projectile (`FUN_004d3860`, `FUN_004d37d0`), son contact (`FUN_0046ad90`), les
   explosions (`FUN_004d2b40`, `FUN_004d2aa0`, `FUN_004d2690`), sa fin (`FUN_004d45e0`, `FUN_004d3dc0`) et les marques d'impact
   (`FUN_00560f70`, `FUN_00560f10`).
   Suite, dans l'ordre :
   - la suite des armes : **les modèles de collision des entités dans l'outil**. État au 13.11, séance 4 (voir « Fait ») : le
     test général `FUN_0056c770` (`CCollisionBalayee::TestGeneral`, `src/collision/Balayes.h`) sert au monde (`TesterMonde`, la
     collision de la zone vue comme un seul modèle posé à l'identité, la grille de l'outil au lieu de l'arbre) et **aux objets
     cassables** (`DonneesObjet`, `CVueObjet`, `TesterObjet` dans `outils/lancer_lua.cpp` : le .col de même nom, posé par la
     matrice de son placement, `CObjetOutil::rot` ; ses boîtes par `FUN_00576660` ; **son arbre de partition** s'il en a un).
     L'arbre et son parcours sont recréés (`src/collision/Arbre.h`, `CArbreCollision` : `FUN_005616a0`, `FUN_00561750`,
     `FUN_005615a0`, `FUN_00564a00`, `FUN_005641c0`, la pose `FUN_00561790` qui remet les nœuds du fichier dans l'ordre de la
     mémoire, le constructeur `FUN_00561690`, et la descente `00561080` pour les modes 1 et 3). La règle supposée de la première
     image du vol (`q.sorti`) est retirée : le monde compte dès le premier pas. Restent supposés : la rotation du projectile (non
     suivie), la pose des os d'un piéton (par l'animation depuis le 16.11 : point 1), l'échelle d'un objet (non suivie : aucune dans les missions), le
     tri des entités proches (l'outil prend la sphère englobante du modèle de l'objet). Dans l'ordre :
     1. **la pose des os d'un piéton par l'animation : ce qui reste** (16.11, 17.11, 21.11, 22.11 et 23.11, voir « Fait »). L'outil pose les
        six sphères de `FUN_00572680` sur les os de l'animation que porte **le lecteur du piéton** (`CLecteurAnim`,
        `src/anim/AnimTrack.h` ; dans `outils/lancer_lua.cpp` : `CLecteurOutil`, `AvancerLecteurs` une fois par image,
        `PoseDeLaPlace`, `PoserOs`, `AnimationParHache`). Depuis le 21.11 le lecteur est recréé et branché : la place
        (`FUN_006b2560`), le poids de la couche (`FUN_006b26f0`, **la fonction cherchée le 17.11**), le lancement
        (`FUN_006b6570`), la pose sur un rang (`FUN_006bcad0`), les gardées (`FUN_006b9130`, `FUN_006b5950`) et la mise à
        jour par image (`FUN_006c05b0`). Ce qui reste, dans l'ordre :
        a. **l'échelle du bassin : faite le 23.11** (voir « Fait »). Reste : aucune animation de MAINPED.HXD ne porte le
           drapeau 0x200 (l'os 2 au lieu de l'os 1), la branche n'est donc vue par aucun essai ; 3 groupes sur 271 ont
           un réel de référence qui n'est pas la norme de l'os 1 de leur squelette (IDLE_GSF_A, B et C : 0,8436 contre
           1,0944 sur gn_asiangirl.mxd), non expliqué ;
        b. **la piste Locomotion : sa branche commune est faite le 23.11** (voir « Fait »). Ce qui reste, dans l'ordre :
           - **pistes sans vitesse et déplacement des piétons : faits le 25.11 ; CombatLoco, FollowPath et la couche du
             joueur : faits le 26.11** (voir « Fait »). Ce qui reste, dans l'ordre (le prochain chantier est le premier) :
             0. **le prochain chantier : la fin de la prise de 1_02 sans la liste inconnue d'IsUsingDoor** (b, « ce qui reste
                posé à la main » : juger IsUsingDoor fausse, sa vraie valeur dans l'outil, fait échouer 1_02 ; mesuré le 22.12),
                **puis les supposés de la boucle des côtés** (d, « Le 22.12 » plus bas : 0xc2b110 et 0xc2b10c par 00483540,
                [esp+0x17] par la caméra proche, +0x13c0, l'autre piéton qui ne répond pas), **puis la vitesse au contact qui
                agit** (d, « Le 21.12 »), puis les points suivants. **Faits le 22.12 (séance 1)** (voir « Fait ») : la boucle
                des côtés de 00481f20 lue, recréée et agissant sur le joueur dans l'outil (7883afa, 64d86c9, 4875595), 00485900
                (f8aa661), cinq juges de conditions (e4c9ee5, fc3b2fa, e2ce568, 1455711, 6f0ee26). **Faits le 21.12 (séance
                1)** (voir « Fait ») : la réponse de 00481f20 au contact lue et recréée (CSolDuPieton, src/peds/SolDuPieton.h :
                774958e, 9bd25cb, 227ab08, feca965), la montée et la matrice de la sonde du sol (ed1df19), le balayage des
                listes suivi (7e06da4), la réponse branchée (ffd56d9) puis agissant sur la position du joueur (8384e04),
                FUN_004734b0 (2282817). **Faits le 20.12 (séance 1)** (voir « Fait ») : les champs physiques
                d'un piéton (7087642), le relevé +0x1588 (746ab0f, 3a8ae12), les modèles 0xcf3124, 0xcf3128, 0xcf312c
                (b374073), la sonde du joueur branchée dans l'outil en observation (cfe3181, f94bd21, 88d386e, 619ea9e),
                004853e0 (1bd90f6). **Faits le
                18.12 (séance 2)** (voir « Fait ») : toutes les appelées que la méthode +0xa4 de CPed passait par `m` sans les
                avoir lues, sauf la pose de la position (bd75aed, a3197bc, bc481e4, c32af56, aa5c252, 63ea741). **Fait le
                18.12 (séance 1)** : la méthode +0xa4 de CPed, FUN_0047ef50, recréée en entier
                (src/peds/ContactPieton.h ; 04f6d52, 2c0d745, cce50f5, 52fa757, 8f4d0ad, a056784), et FUN_0047a5b0, la réponse
                qu'elle donne à la plupart des piétons (98293b1). **Faits le 16.12 (séance 1)** : la prise de 1_02 par les boutons (b : ed23dfa, 150d4d1,
                bb86c92, a460551) et la condition AIIsPlaying (77b25b3). Faits le 15.12 (séance 2) : la piste Collision avant la
                méthode du coup (6cd65dc), la sonde 0047fdb0 et ses deux parcours (d, 8196e49, f3236e7, 5e6899d), le glissement
                sur une pente (point 4, ebb842f), la phase à quatre tronçons (point 2 de la piste Locomotion, 32985d8). Faits le
                15.12 (séance 1) : le relais au partenaire de prise (a), le lâcher de prise de PedReset, le pool 0xcf306c de
                005701e0 (c), la copie d'une pose et 006b4350 (point 1 c). Faits le 12.12 (séance 3) : le coup reçu par
                HitTreeBase et la parade cassée, MissionCanLaunch, le piéton sans sol de 004812d0, le saut (00476c20). Dans l'ordre :
                b. **la prise de 1_02 : faite le 16.12** (voir « Fait »). 1_02 passe par la vraie prise, au bouton 3, et la
                   commande ne pose plus aucun nœud de prise (docs/missions.md, « Suite », le 16.12). Ce qui bloquait depuis cinq
                   séances : le nœud « …/GrappleOpps/#1fa5b359/#524e0ab8 » est GrappleOpps/Default/DirectionalPush de
                   Grapples.cat (#1fa5b359 = « Default », #524e0ab8 = « DirectionalPush » : tools/cat.py écrit les noms qu'il
                   résout, une recherche par le hachage ne trouve donc rien ; `tools/cat.py Grapples.cat --pistes --mots` montre
                   les mots des conditions). Sa banque porte « WeightedRandom[1 ; 1] OR ActionRequest[3,1] » et la WeightedRandom
                   a l'octet +0xc : fausse pour un piéton dont l'IA joue « Controller » (le joueur). **Ce qui reste, dans l'ordre** :
                   - **le bully couché ne se relève pas seul** : après PushFwd/RCV il reste dans /Global/HitTree/Standing/PostHit/
                     BellyUp/On_Ground (mesuré : de 58,51 s à la fin d'un essai, 112,93 s). La commande de 1_02 appuie le bouton 3
                     devant lui à 61 s (…/TrainingPlayer/Attacks/GroundAttacks/GroundAttacks/#70ae2e02/#12b9c758, la cible joue
                     GroundMount/Mounts/RCV/BellyUp), après quoi il joue BellyUpGetUp. À lire : ce qui le relève dans le jeu (un
                     On_Ground de HitTree.cat porte une Opportunity « si ActionNodePlayTimePast » vers BellyUpGetUp, une
                     OpportunityStruggle (80=31, 84=5, non suivie par l'outil) et un spawn Reversals/AnyStruggle/WaitForInput) ;
                     ActionNodePlayTimePast est jugée par l'outil (FUN_005fbfc0), sa valeur ici n'a pas été regardée ;
                   - **JointDriver** (src/anim/JointDriver.h) : le choix des entités (FUN_0060b1c0) et la fin (FUN_0060b2d0)
                     sont recréés, le lancement 00612b00 est lu (son déroulé est écrit en tête du fichier) ; la place du
                     « dummy » tenu est supposée (JointDriverPlaceDummy). Non lus : le JointConstraint (table 0x94d28c, créé par
                     00733170, son squelette MODELS\MOT_CTRL.MXD par 007330d0, sa mise à jour par 007323e0 → 00731690),
                     006c1f10 (le lien du « ROOT » à l'articulation de référence), 0072ed00 → 0072e9c0 (l'attache à
                     l'articulation contrainte), les fondus +0x34 et +0x38 (00607640 pour un réel négatif), l'octet +0x1624 du
                     piéton contraint (lu par 00474820 seulement), le mot +0xe4. Non suivis par l'outil : les mains (88=1,
                     92='GrappleAnchor'), les JointDriverParametric (GrappleLoco/Turn : MOTIONCONTROLLERS\CCW) ;
                   - **la garde de l'octet +0xd de WeightedRandom** (0x600b36 : la cible de 00496fb0, un piéton, et 00486760
                     sur son +0x668 ; posée sur 293 des 2 272 WeightedRandom) : non lue ;
                   - **FUN_004744e0** : les quatre modèles sans sphères (les mots 0xbf42dc, 0xbf42d4, 0xbf42d0, 0xbf42cc) et le
                     mot +0xa4 du piéton ne sont pas suivis ; le réel 0xcf311c est écrit en 0x571500 avec le réel 0x90d0a8
                     (0,35), lu après le commit ; les replis de la cible de FUN_005ff1d0 (FUN_004d7630, +0x544) non plus ;
                   - **ce qui reste posé à la main dans la commande de 1_02** : les `--sequence` de 48, 51 et 53 s (les leçons
                     d'avant la prise), la parade (`--jouer` de 42 et 45 s), l'humiliation (`--jouer …/Humiliate_Init@84`), et
                     `--frapper` (un coup léger toutes les 0,6 s). **Mesuré le 22.12 (1455711)** : IsUsingDoor (FUN_00606b00,
                     recréée : ConditionUtiliseUnePorte) est sous « not » dans les conditions de GIVE et RCV de Grapples.cat
                     (tools/cat.py Grapples.cat --pistes --mots, lignes 107, 1731, 1742, 2261, 2275, 2292, 2306). L'outil la
                     juge -1 : la liste est inconnue. Jugée fausse (l'outil n'a pas +0x1dd4, l'entité qu'un piéton utilise), la
                     liste passe : à 61,55 s le contrôleur du joueur ne va plus à /Global/TrainingPlayer/Default/#1fa5b359,
                     PedReset ne lâche plus le partenaire de prise à 61,58 s, et 1_02 échoue à 88,64 s. La commande de la prise
                     (le bouton 3 de 61 s à 62,5 s, le bouton 2 à 65,5 s) repose donc sur cette liste inconnue : à refaire avec
                     IsUsingDoor fausse, en lisant ce que GIVE et RCV jouent alors (la prise continue : sur quel bouton elle
                     finit dans le jeu) ;
                   - **les conditions que 1_02 juge encore -1** (la fin de son journal, « conditions pas encore lues ») :
                     TargetFriendsAttacker (00601010, 309 octets ; 5 800 jugements), SpecialPoints (FUN_005fdab0 et
                     FUN_005fb850 recréées le 22.12, e2ce568 : ConditionPointsSpeciaux ; reste -1 parce que l'outil ne suit pas
                     +0x18c8 : écrit à 4 en 0x4803ff (dans 0047ffe0), par 00478e30 (un mot +0x78, non lu : sans doute la fiche
                     de statistiques, à lire), par PedSetSpecial (00474200), 00472c80 et 00476fa0 ; 4 847), FactionScan (775),
                     IsPlayerFacingMirror (00606890, 271 octets ; 604), AcquirePunishableTarget (57), TargetProjectile (19),
                     IsUsingDoor (recréée, gardée à -1 : voir le point d'avant). Jugées depuis le 22.12 : PlayerInTriggerVolume
                     (FUN_005ff940, e4c9ee5 : GirlsBathroom1 et 2, faux), InTriggerVolume (FUN_005ff8d0, fc3b2fa : CafTrigger,
                     absent des déclencheurs de l'outil ; s'il est chargé dans le jeu à ce moment n'est pas cherché),
                     DamageFromBurningFire (FUN_0065ab60, 6f0ee26 : l'arme du coup à −7, faux). Dans les autres missions
                     restent aussi #51223f18, #2d6e411a, #615bb746, #1c54efa3, #00f5a5d8, #358047dd, #50fdfde3 (noms non
                     cherchés).
                   Lu et écarté le 15.12 (séance 1) : l'ordre des scripts et des piétons dans une image (0042fd60 : les scripts
                   avant les piétons ; l'inversion casse 1_02).
                a. **le relais au partenaire de prise : fait le 15.12** (58d707d, `RelaisAuPartenaire`, src/peds/CoupRecu.h ; les
                   dix-huit arguments de 0047b810 comptés). Supposés : le mot +0x1348 du partenaire nul (PedReset le remet à 0 ; ses
                   autres écritures, 0x416e89, 0x417455, 0x484ea0, 0x61642c, 0x6ac96d, 0x6acd25, non lues), l'octet +0x43c (le 10e
                   argument) baissé. Aucun coup relayé dans les sept missions (test_actionbank seulement). Autres
                   faits sur le coup reçu : le joueur frappé pendant qu'il se relève (BellyUpGetUp lève le drapeau 13 :
                   SetPedFlags 24=01, 28=13, baissé à l'arrêt, 12 = -1) descend dans HitTreeBase/DEFAULT/#708a1524 (« si
                   PedFlags[13] … ») : DamageHandle 1, l'Opportunity vers KnockOuts (« si Not MePlaying[0x5d66779] ») et le SPAWN
                   Uninterrupable_Hits : c'est le jeu (56 fois dans 1_03) ;
                c. **les piétons hors de la zone visible** : le passage de 004812d0 de 0x4813ab à 0x4815c4 est recréé
                   (TesterSolDuPieton, src/peds/Pose.h, a897b11) mais **non branché** : il lui faut 005701e0, **recréée le 15.12**
                   (d333e02 : `ZoneDuPoint`, src/core/PavesDeZones.h, avec 0056eca0 et 0056f6f0 ; un seul groupe de quatre bits
                   non nul dans les masques, pas un seul bit), et le contenu du pool 0xcf306c, que l'outil n'a pas : créé par
                   00570450 avec une première entrée « generic » ; ce qui remplit ses masques (+0, +4), ses rectangles et son
                   octet +0x28 n'est pas lu (chercher les écritures de l'octet +0x28 des entrées de 0x30 octets). Les piétons « dans la mer » de 1_02 (2, 3, 4 à (−634 ; −313 ; 0), la zone de
                   l'école, la zone visible 0) seraient trouvés par 005701e0 et ne seraient pas figés : leur cause est ailleurs
                   (d'où vient la zone d'un piéton, non cherché). Restent aussi : 004a4eb0 (aller au point de SeekToSurface, 332
                   octets), 004996f0 / 00499530 (la laisse), 005eb050 (le maillage), 0041a800 (la distance) ;
                d. **la chute** (ChuteDuPieton, FUN_00473a70, non branchée) : les seuils sont lus (PlayerButes de Globals.cat :
                   +0x100 = 2, +0x104 = 0,4) ; FUN_00476c20 est recréée (SauteOuGrimpe). **La sonde est recréée le 15.12 (séance
                   2)** : FUN_0047fdb0 (`CSondePieton::Sonder`), FUN_0047ab70 (`SondeProches`, le tableau +0x1588 compté par
                   +0x15f4) et FUN_0047af60 (`SondeSecteurs`, les listes de rang 1 à 3 des secteurs +0x178), src/peds/Sonde.h,
                   test_armes ; non branchée. **La méthode +0xa4 de CPed est faite le 18.12** (FUN_0047ef50,
                   `CContactPieton::Tester`, src/peds/ContactPieton.h, test_armes ; son en-tête dit les morceaux, dans l'ordre
                   de l'assembleur : Tester, SansPietons, Reponse = ContactDeCote + Deplacement + NormaleEtCompteurs, Fin ; et
                   FUN_0047a5b0, `Repousser`). 00481f20 l'appelle par la sonde en 0x48294e avec arg5 = 0 (« push 0x0 » en
                   0x48292e) : toute la réponse joue. **Ses appelées sont lues et recréées le 18.12 (séance 2)**, sauf la pose
                   de la position 0041c390 (83 octets, son décompilé lu : les trois réels dans la ligne +0x30 de la matrice +0x14
                   si elle existe, son quatrième mot étant ce que la pile porte, et dans +4, +8, +0xc ; son assembleur non lu) :
                   FUN_0046b880 (CPousseePhysique::Pousser, src/entities/Poussee.h, avec la force FUN_0046a690 et le couple
                   FUN_0046a800), FUN_0047c980 (CPietonTouche::Toucher, src/peds/PietonTouche.h) et FUN_0047c6d0 (Bousculer :
                   BUMPSHOVE, SLIGHTBUMP), FUN_00569c70 (CCollisionBalayee::TestLignes), FUN_00738530 (CManette::Vibrer : son
                   appel a un quatrième argument, 1), FUN_004c0d70 et FUN_004ce410 (SpheresVehicule, Place), FUN_004786d0 et
                   FUN_00429350 (Normee, Normer). Elles restent appelées par les crochets de `m` (Methode46b880, PietonTouche,
                   Test569c70, Vibrer, OctetVehicule, Methode4786d0) : le piéton de l'outil n'a ni vitesse de rotation (+0x130),
                   ni masse (+0x158, +0x15c), ni élasticité (+0x164), ni centre de masse (+0x16c), ni le modèle 0xcf3124 du
                   joueur et ses lignes, ni la fiche +0x50 de son modèle ; brancher la sonde, c'est d'abord donner ces champs
                   au piéton de l'outil (leurs valeurs : à lire là où CPed les pose, non cherché). Non lues, trouvées par ces
                   pièces (toutes par `m`) : 00569460 (une ligne contre une boîte, 2 050 octets), 00561700 et 00564d40 (le mode
                   2 de l'arbre), la méthode +0x14 d'une entité (0046a690), 0046db50 (la matrice d'un placement), 0050b5c0 (la
                   vibration elle-même : le mot court en +0x8bc, l'octet en +0x8be), 0048f9f0 (le composant +0xb44), 004853e0
                   et 00485440 (le composant +0x2f0), 004a6000 et 004a6520 (les stimuli, sur 0xc2c1a0), 005a47d0 (sur
                   0xcf4378), 00595a30 et 0059b750 (les sons, sur 0xcf3da0), 004950d0 (le composant +0xb44), la méthode +0x3c
                   d'un piéton (dix-huit arguments, le nom BUMPSHOVE ou SLIGHTBUMP). Non suivis par l'outil : les modèles 0xcf3124 (le joueur : son
                   +0x20 et quatre réels réglés par la fin) et 0xcf3128 (deux sphères posées par l'octet 0xc2b10b) ; les
                   globales 0xc2b109, 0xc2b10b, 0xc2b1a0, 0xc2b1a4, 0xc2b10c, 0xc2b114, 0xc2b118 (qui les pose, non cherché ;
                   0xc2b10c et 0xc2b1a4 sont celles du glissement sur une pente, FUN_0047a130) ; le contact +0x1864 du
                   piéton et ses lecteurs (+0x13a8), les normales +0x188c et +0x1898. Pour brancher la sonde il manque
                   encore, dans l'ordre : le tableau +0x1588 et les secteurs +0x178 d'un piéton dans l'outil (l'outil a les
                   objets et les piétons, pas les secteurs) ; l'état CContactPieton::Etat tiré du piéton de l'outil
                   (position, vitesse +0x124, +0x1474, +0x1310…), les champs physiques plus haut, et la pose de la position
                   (0041c390, à lire à l'assembleur) ; les arguments que 00481f20 passe en 0x48294e (arg1, le centre, le
                   rayon) et la seconde sonde de 0x482a15 (elle part du z plus la méthode +0x70 du piéton fois le double
                   0x90cee0) ; +0x1324, posé à 1 en 0x483103 (après « test +0x1e24, 1 » en 0x4830fc), à 0 en 0x4830e2 et
                   0x4830f0 ; +0x18b0. Lu en passant : 005ebb10 (sur 0xd13730) est la recherche d'une entité dans la table des
                   suiveurs de trajet (le compte +0x580, des entrées de 0x2c octets : CSuiveursTrajet::Trouver,
                   src/entities/SuiviTrajet.h) ; la méthode +0x10 de CPed est 00828240 (« xor al,al ; ret »).
                   **Le 22.12 (séance 1)** (voir « Fait ») : **la boucle des côtés est lue de 0x482456 à 0x4827f0 et recréée**
                   (CSolDuPieton::BoucleDesCotes, 7883afa ; son en-tête dit le déroulé) : quatre passes quand +0x13c0 n'est pas
                   nul (écrit à 1 seulement, par PedReset 006162d0, 006ac910 et 006acba0), le contact +0x1864 oublié quand
                   +0x13a8 est levé sans +0x13ac, FUN_0047ab70 puis FUN_0047af60 avec arg5 = 0 (la méthode +0xa4 fait toute sa
                   réponse ; les piétons sont testés), ou, +0x15f8 levé, FUN_0046c970 par secteur avec (0, 1) ; une passe sans
                   contact arrête ; à la dernière, ou pour le joueur avec 0xc2b110 > 12 (0xa33944), 0xc2b10c non nul et
                   FUN_00476c20 fausse, la position reprend la ligne +0x30 de [esp+0xc0] (la position d'avant le pas). **Dans
                   l'outil** (SonderLeJoueur) : appelée à chaque image (64d86c9), puis agissant (4875595) : la position où elle
                   finit est posée sur le joueur, son compte passe à la sonde du sol. Mesuré : le joueur est repoussé des
                   piétons qu'il touche (de 0,02 à 0,17 m par image ; 1_02 16 images avec contact, 1_03 80, 1_05 163 dont une
                   repose à 113,36 s, 1_07 51) ; il ne passe plus sur la citrouille de 1_05 ; 1_03, 1_05 et 1_07 finissent de
                   0,20 à 0,76 s plus tard. **Ce qui reste, dans l'ordre** :
                   - **les supposés de l'outil** : +0x13c0 levé ; [esp+0x17] nul (posé à 1 en 0x48232f, dans la caméra proche de
                     0x482268 à 0x4823fc : le joueur, +0x13e8 ou +0x131c, 0xc3cc68 et 004f11a0, la distance à la caméra
                     0xc3ccf4 contre 0xc3cd00 × 0x90ce08 ; non lue au-delà) ; 0xc2b110 (compté de 1 en 1 dans 00483540 en
                     0x483453, remis à 0 en 0x4834b4, 0x4834de, 0x4834ec et par 004750b3 ; à lire : ce qu'il compte) et 0xc2b10c
                     (posé à 1 par le morceau de l'octet 0xc2b10b de la méthode +0xa4, CContactPieton::SansPietons, g.c2b10c ;
                     remis à 0 en 0x4834a3) : l'outil les tient à 0 ;
                   - **l'autre piéton ne répond pas** : dans l'outil seul le joueur a la sonde et la boucle ; le piéton touché
                     n'est ni repoussé ni arrêté (dans le jeu, sa propre boucle le fait) ;
                   - la citrouille (un objet cassable) n'est plus touchée dans 1_05 (le trajet a changé) : la poussée
                     FUN_0046b880 et la casse restent non suivies.
                   **Le 21.12 (séance 1)** (voir « Fait ») : la réponse de 00481f20 est lue à l'assembleur de 0x48240e à
                   0x48294e (sauf la boucle des côtés) et de 0x482953 à 0x483156, et recréée par morceaux
                   (src/peds/SolDuPieton.h, test_armes) : la montée (Montee, 0x48240e : le piéton qui descend est tenu à sa
                   hauteur d'avant + 0,05 pendant la boucle des côtés, puis rendu), la matrice de la sonde (MatriceDuSol,
                   0x48280b : x, y du piéton maintenant, le plus haut des deux z : **le balayage de la sonde du sol est
                   vertical**, de longueur nulle sur le plat ; la position d'avant, +0x1564, n'y sert que par son z), les deux
                   sondes (SondeDuSol : la seconde part 0,77 m plus haut, FUN_004747d0 = 2 × 0xcf311c, fois 1,1, avec arg5 ;
                   rien touché : +0x1324 = 1 et le z d'entrée), la pose au contact (PoserAuContact : la fraction − 0,005 ; le
                   contact du sol en +0x1be, +0x173c à +0x1770, +0x1758 lié ; +0x175c, la normale gardée, sauf une pente de
                   plus de 20° (0xc2b1a8 = cos 20°, FUN_008dbf60) sur une entité dont la méthode +0x14 est vraie), la vitesse
                   (VitesseAuContact : rien si vz ≥ 0 ; vz = 0 sans +0x1474 ou si n.z ≤ 0 ; sinon vz × (1 − 0,1 n.z) et une
                   poussée le long de la pente de facteur 0,3, 0,1 ou 0,005 selon h · n et la droite du piéton,
                   FUN_004735a0, FUN_004734b0 ; +0x1490 sur les surfaces 8, 0x23, 0x2a, 0x38, 0x3a ; vz gardée négative),
                   l'atterrissage dur (AtterrissageDur, vz < −0,3 avec +0x1318 nul, et +0x1318 est remis à 0 en 0x4827f6
                   avant chaque sonde : un point de santé ôté par FUN_004782a0, le retour de la caméra au joueur depuis les
                   modes 2, 0xd, 0xa, 4 ; FUN_00485930, FUN_0048be00, FUN_004255b0). **Dans l'outil** (SonderLeJoueur,
                   CSolOutil) : la sonde balaie à la verticale (B = le z du joueur à la sonde d'avant, supposé +0x1564 ; le
                   z gardé = B, la boucle des côtés n'étant pas suivie ; le compte [esp+0x18] nul) ; +0x15f8 levé, les
                   listes passent par FUN_0046c4b0 (mesuré : aucune entité n'y atteint la méthode +0xa4, le test des sphères
                   FUN_00465bc0 n'est jamais vrai) ; **la position que rend PoserAuContact est posée sur le joueur** : dans
                   1_05, de 117,35 s à 117,71 s, il passe sur la citrouille dpe_pumpkin (z jusqu'à 6,195 au lieu de 5,511),
                   puis l'outil le rend au sol ; les six autres missions ne touchent rien. **Ce qui reste, dans l'ordre** :
                   - **la boucle des côtés** (de 0x48252b à 0x482777 : pour chaque secteur, 0046c970 (recréée :
                     CVolProjectile, src/objects/Projectiles.h, « BalayerSecteur ») sur ses listes avec la matrice
                     [esp+0xc0] (la position +0x1564 d'avant le pas) ; un contact monte le compte [esp+0x18] (0x482735) ; à
                     la dernière passe (ebp = edi − 1), ou pour le joueur avec 0xc2b110 au-dessus de 0xa33944, 0xc2b10c non
                     nul et FUN_00476c20 fausse, la position est reposée sur [esp+0xf0] (0x482779) et le compte remis à 0).
                     Non lue : de 0x482456 à 0x482735 (le choix des listes par +0x13c0, +0x13a8, +0x13ac, les passes edi).
                     C'est elle qui arrête le joueur contre un objet ; sans elle, l'outil n'a que la sonde du sol. **Un essai
                     fait avant ed1df19, avec l'ancien arg1 (la position d'avant : un balayage horizontal), a mesuré** : le
                     joueur arrêté contre la citrouille de 117,35 s à la fin de 1_05 (posé à 0,08 à 0,25 m en arrière à chaque
                     image) et 1_05 en échec ; défait sans commit. Avec la boucle, la citrouille (un objet cassable) devra
                     aussi être poussée ou cassée : la poussée FUN_0046b880 passe par `m` sur rien dans l'outil (supposé :
                     la cause, non mesuré) ;
                   - **la vitesse au contact qui agit** : l'outil n'intègre pas la vitesse du joueur (VitessePieton la refait
                     des positions) et n'a pas +0x1474 (DeplacementPieton.h, `locomotion` : FUN_00469760 à la place, non
                     suivi) ; mesuré dans 1_05 : la vitesse du joueur est nulle à chaque contact, VitesseAuContact rend dès
                     sa première ligne. Les champs du contact du sol (+0x1758, +0x1744) sont ceux que lit le glissement sur une
                     pente (FUN_0047a130, GlisserSurPente, non branché) ;
                   - **l'appelante** : ProcessCollision (004839c0) et 00483540, et les deux arguments de 00481f20 (l'octet
                     [esp+0x190] lu en 0x481f2b : non nul, la sonde n'est pas sautée par 004ce540 / 006ca660 ; l'octet
                     [esp+0x194] lu en 0x4821d4 : 0047d9f0 ou la méthode +0x94) ; la caméra proche (de 0x482268 à 0x4823fc,
                     0xc3cc68, 0056ea30, 005646e0) ; la suite après 0x483156 ; 00485900 (38 octets, appelée par
                     FUN_00485930) ;
                   - non lues, toujours par `m` : celles de la liste « Le 20.12 » ci-dessous.
                   **Le 20.12 (séance 1)** (voir « Fait ») : les champs physiques sont posés (CPousseePhysique::PoserCPhysical,
                   PoserCPed : la masse 70, l'inertie 100, +0x160 = 0,4 / 70, l'élasticité 0,05 ; le constructeur de CPhysical
                   00468d40 met la vitesse, la rotation et le centre de masse à 0 et +0x20 et +0xf0 à 1) et portés par
                   CScriptPed::physique ; 0041c390 était déjà recréée (CVolProjectile::PoserPosition) ; les modèles 0xcf3124
                   (quatre sphères, deux lignes), 0xcf3128 et 0xcf312c (le modèle des piétons : sphère englobante (0, 0, 1) de
                   rayon 1) sont posés comme 005712f0 le fait (src/collision/ModelesTemporaires.h ; rien ne les donne encore à
                   la méthode +0xa4 hors de l'outil) ; l'octet +0x50 de la fiche est déjà dans l'outil (CModelEnum::femme) ;
                   le tableau +0x1588 est relevé par FUN_0047a890 (CSondePieton::ReleverProches, et la méthode +0x78 d'une
                   entité, FUN_0044bea0, FUN_004cf210, FUN_0044cbc0, et FUN_00512610) et branché (outils/lancer_lua.cpp,
                   CRelevePieton, ReleverProchesDesPietons : chaque piéton, chaque image, les objets cassables de ses
                   secteurs) ; **la sonde entière du joueur** (FUN_0047fdb0 avec ses deux parcours et la méthode +0xa4, arg5 = 1
                   dans les deux : le test seul) **est appelée à chaque image en observation** (CSondeOutil, SonderLeJoueur) :
                   le journal dit ce qu'elle touche (1_05 : dpe_pumpkin à 117,35 s, fraction 0,304) et quand +0x15f8 change
                   (à chaque fondu). Mesuré : FUN_0047af60 ne teste jamais un piéton (arg5 levé : elle passe tout piéton) ni un
                   objet qui ne suit pas de trajet ; la sonde du sol ne voit donc que les objets du tableau +0x1588 (rangs 0 et
                   1 : les bâtiments, que l'outil n'a pas en entités, et les objets), les véhicules et les objets sur un trajet.
                   **Ce qui reste, dans l'ordre** :
                   - **la réponse de 00481f20** (5 656 octets, appelée par ProcessCollision 004839c0 et par 00483540) : lire de
                     0x482953 à la suite. Touché (« test al,al ; jne 0x482a22 ») : de 0x482a22, la position moins le point du
                     contact local (FUN_00414a20 en 0x482a6c), la fraction moins le double 0x90c740 (0,005), puis des produits
                     (non lus au-delà de 0x482ac8). Rien touché, [esp+0x18] nul et FUN_00476c20 (SauteOuGrimpe) faux : une
                     seconde sonde (0x482a15) part du point [esp+0xf0] avec z + la méthode +0x70 du piéton × le double 0x90cee0,
                     avec **arg5 = 1** (« push 0x1 » en 0x4829a5 : sans FUN_0047af60, et par les listes, les rangs 0 et 1
                     seulement) ; ni l'une ni l'autre : 0x4830fc (+0x1324 : à 1 en 0x483103 après « test +0x1e24, 1 », à 0 en
                     0x4830e2 et 0x4830f0). Ce qui précède l'appel (de 0x481f20 à 0x48294e : arg1 est la matrice locale de
                     [esp+0xcc] redressée par FUN_004134b0 en 0x482858, le z de la position monte de [esp+0x44] en 0x4828c7
                     avant la sonde) n'est lu qu'en partie : le lire, c'est savoir ce que l'outil doit passer en arg1 (il prend
                     la position du joueur à la sonde d'avant, supposé) et à quel moment de l'image (supposé : après le pas,
                     dans AvancerPietons ; l'outil déplace le joueur hors de cette fonction, d'où la position d'avant) ;
                   - puis faire agir la sonde sur la position du joueur (la réponse lue), mission par mission, en mesurant ; si
                     une mission échoue, défaire et écrire la cause ;
                   - non suivis par l'outil (CSondeOutil) : le balayage des listes FUN_0046c4b0 quand +0x15f8 est levé (pendant
                     les fondus : rien n'y touche), la paire du contact (FUN_0046b720), les bâtiments (rang 0) et les véhicules
                     (rang 2) en entités, la cible du composant de visée (le `verrou`, supposé) ; Methode14 d'un CObject est
                     00828240 (faux) ;
                   - non lues, toujours par `m` : 00569460 (une ligne contre une boîte, 2 050 octets), 00561700 et 00564d40 (le
                     mode 2 de l'arbre), 004a6000 et 004a6520 (les stimuli sur 0xc2c1a0), 005a47d0 (sur 0xcf4378), 00595a30 et
                     0059b750 (les sons), 0048f9f0, 004950d0 (lue le 20.12 : seulement pour le joueur et une entité non nulle,
                     00494ea0, puis 0049d950 sur 0xc2c108 avec l'entité ; faux : 004a6520 sur 0xc2c1a0 avec 0x38, le piéton,
                     l'entité et deux fois le réel 0x9009ac ; ses trois appelées non lues), 0050b5c0 (lue le 20.12 : la
                     vibration elle-même, XInputSetState, l'ordinal 3 de XINPUT1_3.dll, sur une manette XInput (l'octet +0) avec
                     b × le double 0x9147d8 (255,996) sur un moteur selon c, réessayé 5 fois, 0x7d00 si l'un des octets
                     0xc1a99a, 0xc1a999, 0xc1a998 est levé ; sinon CreateEffect (+0x48) de DirectInput, GUID_ConstantForce
                     0x9a20d4, sur chacune des +0xfc entrées de 0x30 octets en +0x18 ; le champ dwSize de la structure n'a pas
                     été trouvé : non recréée, c'est de la plateforme).
                e. **la sortie de l'outil qui changeait avec sa construction : faite le 06.12** (3e8ce91, voir « Fait ») ;
             1. **la rotation de l'image : faite le 29.11** (voir « Fait »). 006b6900 est recréée (`AgrRotationImage`,
                `AgrDeplacementRotation`, src/anim/Agr.h) et branchée (`DeplacementDuLecteur`) ; la rotation atteint
                `CDeplacementPieton::rotAnim` et le cap. **Elle ne se voit dans aucune des sept missions** : les
                animations 0xc0 qu'elles jouent (WRITHE_BACK_GEN, HIT_KD_DROP, PUNCH_SLOP_1, GROUND_BOUNCE_LEGSUP,
                HEAVY_PUNCH_2, NIS\1_07_BUCKYPICKUP) rendent toutes l'identité (ARROW n'y tourne pas, mesuré). Elle se
                voit dans test_hxd (RUNSTOP180 : 180,0°) et dans un essai de l'outil : 1_01 avec `--jouer
                "/Global/GrappleLoco/#1b181a62/#562097bd/#0b57e31d/#0996cfd5:Act/GrappleLoco.act@5"` (le tour de la prise
                GRAP_TURN_CW_GV) : « le piéton 0 a tourné de −8,6° … sur 0,20 s » à 5,25 s. Les arbres qui les citent
                (lecteur d'arbres de la séance) : RUNSTOP180 dans `NPC1_09.cat` (sous #46839b0c/#0ec298f9/Locomotion/
                #0976d4d8/…), GRAP_TURN_* dans `GrappleLoco.cat`, et l'un des trois dans `SledgeHammer.cat`. Restent supposés : la pose de l'appelante à l'instant +4 est celle de 006be250 ;
                00413930 (lue en partie) sans effet ; l'inverse d'un quaternion nul (non vu) ; le squelette
                MODELS\PEDS\PLAYER est celui du seul joueur ;
             2. **le joueur hors des gestes de l'outil : fait le 05.12** (voir « Fait »). La règle de 6163b33 est retirée
                (0709ae3) : elle cachait une couche de locomotion qui ne sortait jamais (sortie au −1 de la piste
                d'animation, pris pour un fondu d'entrée ; la fin FUN_0060c890 est lue : le fondu +0x48 de la piste
                Locomotion, 0,5 s'il est négatif). PedVelocity est jugée (d734930 : sans elle WalkStop ne passait pas et
                l'arrêt ne finissait jamais). Toutes les pistes spawn du joueur ont leur contrôleur (17126ac), sauf quand il
                tient une arme : la racine à la place de l'arbre de l'arme fait échouer 1_04 à 49,17 s (essayé, non
                expliqué). Le virage 00608220 est recréé et branché pour tous les piétons (a5fc647, e81a8c4, faef9ea).
                Restent supposés, côté manette (le joueur, pas le moteur) : le lâcher à la distance voulue plus le
                glissement v × f / 2 de la couche ; le lâcher quand le piéton poursuivi meurt (558de54) ; `--frapper`
                (79e1d96 : un jab toutes les 0,6 s tant que le piéton a plus de 0 point) ; la manette porte toujours le
                joueur elle-même (sa position, z compris, le long de la trace) : ses animations ne le portent que hors
                d'elle ;
             3. **la mort du joueur fait échouer la mission : fait le 29.11** (`PartiePerdueDuJoueur`, FUN_004311e0, voir
                « Fait »). Non refait : la suite de FUN_004311e0 depuis 0x4312dc (005d7f70, 005d9ac0 et la suite, l'octet
                +0x2df5) ; le « DEAD » hors mission n'a pas de suite dans l'outil ;
             4. dans `FUN_0047d510` : **FUN_0047a130 recréée le 15.12 (séance 2, ebb842f ; `GlisserSurPente`, avec FUN_00472bf0,
                src/peds/DeplacementPieton.h ; test_animtrack), non branchée** : restent 00479e70 (690 octets, trois lignes par
                00461d50, lue en partie le 15.12 : le pied, la ligne vers le bas, la valeur absolue comparée au réel 0x90cd88 et
                le seuil 0xc2b1a4), la LocomotionSlideTrack (0061a720, 006085e0, 0061a940, 00615410) et les deux seuils du
                .bss (0xc2b1a4, 0xc2b1a8 : qui les pose, non cherché). Lu avant : le glissement sur une pente (lu le 05.12 de 0x47a130 à
                0x47a270 et dans l'index : +0x1530 non nul remet +0x18d8 à 0 ; la normale du sol +0x1744 (z) sous le
                seuil 0xc2b1a4 (0xc2b1a8 pour le joueur avec l'octet +0x130c), l'entité du sol +0x1758 non nulle et
                l'octet +0x16cc baissé, puis un test de trois lignes dans le monde par 00479e70 → 00461d50 (le rayon dans
                le monde, non lu) ; le temps +0x18d8 monte de dt jusqu'au réel 0x900c14 ou descend de (+0x18d8 / k + 1) ×
                dt ; positif, une LocomotionSlideTrack temporaire est jouée (006085e0, 0061a940, 00615410)) : **l'outil
                n'a ni la normale ni l'entité du sol des piétons**, la fonction n'y ferait rien ; **l'octet +0x16cc est
                l'eau, pas le sol** (d09e6a0 : FUN_00475650 lue jusqu'à 0x4756c9, `TesterEau`) : ce que le piéton fait dans
                l'eau (de 0x4756d6 à 0x47581c) est refait le 12.12 (8712e2a, src/peds/Nage.h) ; supposé : le piéton pèse ; la valeur de
                +0x1334 à la création (l'outil suppose 1 ; le constructeur 0047ffe0 ne l'écrit pas, cherché le 06.12 dans
                build/bully.asm : ses écritures en mot sont en 0x60c7f1, 0x60c89d, 0x60d641, 0x60e0eb et 0x61649e) ;
                LocomotionJump (0060d630, 0060e0e0) ; PedReset (006162d0) : point 7 bis ;
             5. supposé dans l'outil : **un piéton que l'outil a déplacé à l'image d'avant n'avance pas de ses
                animations**, et une marche de l'outil sans couche de locomotion vivante garde le pas de l'outil ;
             6. la première seconde d'une couche (36d47ed) : 67 lignes sur 128 suivent le fondu d'entrée depuis l'arrêt,
                29 la piste ; 19 entre les deux (supposé : une gardée en mouvement) et 13 ailleurs. Les gardées qui ne
                sont pas des couches de locomotion ne sont pas avancées (`ParImage`, comme `FUN_006c05b0`) : à confronter ;
             7. les commandes de missions : **faites le 06.12** pour les jabs de 1_02 et de Davis (`--frapper`), les
                tirs de 1_04 (`--mitrailler`), les bullies de 1_03, 1_05 et 1_07 (`--battre`), la dalle de Davis
                (`--entrer-dessus`) (voir « Fait »). Restent calés à la main : les `--courir` de 1_05 et 1_07 et les
                bornes de fin des `--battre` (le joueur court au point suivant à un instant fixe), les portes de 1_03
                (80 et 96 s), l'humiliation de 1_02 à 80 s (la seconde après `HUMILIATEX`, 79,76 s), le jab de 38 s sur
                le bully 5 de 1_03 ; les règles de la manette (l'ordre, 0,6 s, 0,14 s, une seconde avant le premier jab)
                sont supposées ;
             7 bis. PedReset (006162d0, lu à l'assembleur en entier le 15.12 ; **le lâcher du partenaire de prise est refait**,
                f39d414, `RemiseDuPieton` : vu dans 1_02, 1_05, 1_06_01 et 1_07 ; le reste non refait, avec 00477320) : à son lancement, sur le piéton, +0x1d58 (la
                gravité) prend le réel 0x90d0c0 (0,016, lu dans le .rdata), le bit 0x2 de +0x1bc (`pese`) est levé, +0x1334
                (`parAnimations`) à 1, +0x1474 et +0x1484 à 0, +0x1530 à 0, et une vingtaine d'autres champs (+0x1344,
                +0x133c, +0x13c0, +0x1450, +0x131c, +0x1458…) ; la laisse, la prise +0x155c et l'arme +0x548 relâchées.
                Ses pistes sont lues des centaines de fois par mission (compté le 06.12 par une trace temporaire : 20 dans
                1_01, 370 dans 1_02, 418 dans 1_05), mais l'outil pose `pese` à chaque image et ne baisse jamais
                `parAnimations` ni ne lève `locomotion` : rien ne se verrait avant que l'outil ait la gravité et le sol ;
             8. la troncature à l'image de 006be250 (u × 511, ou × 65 535) n'est pas refaite. Lu le 29.11 (006be250 de
                0x6be337 à 0x6be427 ; 006bd470 et 006bd660 dans l'index) : l'entier tronqué ne sert qu'à chercher les clés
                qui encadrent l'instant (006bd470 compare au mot de la clé >> 4 & 0xff80, 006bd660 au mot +2 de la clé) ;
                l'interpolation est faite par la fonction du type ([esi+0x44], appelée en 0x6be425) avec le réel
                u = t / durée (fst [esi+4]). La différence avec l'outil ne tient donc qu'aux bords (un instant à moins
                d'une image d'une clé). Non lu : la fonction de chaque type ; le cas des drapeaux 0x40 et 0x8 de
                l'enregistrement (+0x18), où le dernier os n'est pas décodé (le compte +0x2c moins 1, 0x6be3e0) ;
           - **l'autre branche de 00613480** (l'octet 76 de la piste, de 0x613623 à 0x614f71 : 35 pistes sur 343 dans les
             arbres globaux, aucune couche prise dans les missions). Le virage 00608220 est fait le 05.12
             (`CDeplacementPieton::Virage`, branché pour tous les piétons). Restent de son appel (de 0x614f74 à 0x615215) :
             la voie du joueur (+0x1310 = 13, +0x131c non nul, les entiers 0xc2b10c et 0xc2b110 : l'octet du cadre +0x47,
             le vecteur 0xc2b144, 004144f0, 004145e0 avec 0x9e33dc ; vmax tiré du réel +0x34 de la piste ; lu sans être
             compris, de 0x614fa9 à 0x6150d5) et l'octet +0x3a (l'avant retourné, π ajouté) ; le regard de CombatLoco
             vers sa cible, SeekEntityPosition et FaceTarget posent toujours le cap d'un coup (supposé). Les octets 56,
             57 et 58 de la piste sont lus, leur effet non refait ;
           - un nœud dont la piste Locomotion donne un rang autre que 0 garde l'ancienne lecture, sauf la couche du joueur
             (rang 1, depuis le 26.11) ; la méthode +0x40 de
             la table du piéton (non lue : d'où sort la vitesse lue par 00731b90) ; les deux vecteurs dont 00731b90
             mesure l'angle (supposé : l'avant du piéton et son intention de mouvement) ; la phase à quatre
             tronçons (FUN_0072eec0 et FUN_0072ee60, recréées le 15.12, séance 2 : `PhaseQuatre`, `Interpoler` ; l'ordre de ses
             arguments 4 à 6 et 8 à 10 supposé ; le mot 0x20c9024 toujours supposé nul) ; le son du pas (0060e5d0,
             00595a30, 0059cab0, 0059b750, non suivies : l'outil nomme le son). La ligne « les os du piéton N sont posés
             par les deux places de sa couche de locomotion » n'est écrite dans aucune mission.
           **Lu et écarté, à ne pas relire** : 006b5990 (71 octets) et 006be600 (213 octets), des listes de rappels sans
           rapport avec la pose ; 00608760 n'est pas la cadence (17.11) ;
        c. **la fin de l'évaluation de la pose (006be730) : lue en entier le 23.11**, le mélange du déplacement refait
           (voir « Fait »). Restent, non lus ou non refaits : (006b6900 est recréée le 29.11) ; la
           méthode +0x18 d'une couche (celle qui dit si une gardée compte) ; **006b4350 et la copie 006bcbd0 : recréées le 15.12**
           (24ee491, `ElementsDeLaPose`, `CopierPose`, src/anim/AnimTrack.h ; test_animtrack ; non appelées par l'outil :
           l'argument de 006b4350 est [esp+0x80] de 006be730, d'où il vient n'est pas relu ; sa fonction +0x3c n'est pas lue) ; la fin de 006be730 n'est écrite qu'en commentaire
           (`CLecteurAnim::DeplacementDesRangs`, `src/anim/AnimTrack.h`) ; l'évaluation sans pose 006bd150 est refaite
           mais l'outil ne l'appelle pas (supposé : les piétons hors champ) ; son crochet de mise au point (0xbb6458,
           0x20c48fc, 0x20c48f8) n'est pas refait. Toujours non lus : le décodage 006bd810 (2 615 octets), 006b67b0,
           006b6690, **la fonction qui mêle un os** (+0x40 de la pose :
           l'outil suppose une interpolation sphérique des rotations, le bassin en linéaire), le crochet 006b20c0
           (1 183 octets), **l'octet 61 de l'AnimationTrack** (+0x3d, lu dans `FUN_0060ae00`, non suivi). Supposé dans
           l'outil : l'ordre dans l'image (lancements et arrêts, mise à jour, puis évaluation), le mode 2 qui donne le
           bit 1 du lancement, l'instant d'une animation sans boucle borné à son champ 44 ;
        d. la fin des nœuds (`FinAnimation`) ne suit toujours pas la stat 0x14 ; le joueur a maintenant STAT_PLAYER
           (`FUN_0049b1b0` → `FUN_00478e30`), dont la stat 0x14 vaut 100 : rien ne change tant qu'elle reste à 100.
        Faits le 17.11 (voir « Fait ») : le nœud sans piste garde l'animation du nœud quitté, le nœud d'un Spawn anime le
        même piéton, le premier enregistrement dont le groupe est chargé, les stats du joueur.
        `LANCER_SANS_OS` rend toujours les trois sphères d'avant. Chaque ligne « le piéton N joue … » de lancer_lua dit
        l'animation, son groupe, son instant, la stat 0x14, le fondu, les couches et la hauteur des six sphères ;
     1 bis. **les tests des deux autres parcours** d'une liste de secteur qui refont le modèle d'un piéton
        (`src/objects/Projectiles.h`, **sans appelant dans l'outil**). **Le lancer est lu de sa construction à ses listes**
        (13.11, séance 5, voir « Fait ») : `FUN_00562f10` (`ConstruireLancer`) le construit (le début en +0x4, la fin en +0x10,
        le rayon en +0x1c, les drapeaux en +0x20, le meilleur contact en +0x34, le filtre en +0x44, les octets +0x41 et +0x42,
        l'entité en +0x0 ; la sphère +0x24 à +0x30 englobe la boîte du trajet élargie du rayon), `FUN_00563f30`
        (`LancerSurSecteurs`) le lance sur les secteurs du carré de cette sphère et les listes choisies par ses drapeaux,
        `FUN_00563aa0` (`LancerSurListe`) sur une liste, avec le test des sphères `FUN_00465a50` (`SphereTouche`, centré au
        début, de rayon la longueur du trajet plus le rayon). Dans l'ordre :
        a. **le test du lancer est lu** (17.11) : `FUN_00569f10` (`CCollisionBalayee::TestLancer`, `src/collision/Balayes.h`)
           n'est pas une capsule mais le test général réduit à une sphère sans modèle : les sphères par `FUN_00576a00`, les
           boîtes par 00576660 (argument), les triangles par `FUN_00575510`, la fraction du contact en entrant comme borne, le
           bit 9 des drapeaux contre le mot +0x18 des données (**ce que dit ce mot n'est pas lu**). Reste à le brancher : il
           lui faut un appelant (point b) ;
        b. **qui lance** : les cinq appelants de `FUN_00562f10` et de `FUN_00563f30` (les mêmes : 004fe060, 978 octets ;
           00504350, 1 077 ; 00505600, 1 796 ; 00507b10, 624 ; 00680f50, 1 639) ne sont pas lus en entier. Seul l'appel de
           00507b10 est lu (de 0x507b10 à 0x507c6d) : rayon 0,3 (0x911e30), drapeaux 0x8b (les listes +0, +8, +4 d'un secteur,
           sans les piétons, et le filtre), le meilleur contact global 0xc216c0, le filtre `FUN_0045ed40` (`FiltreDuChemin`),
           l'octet 0xc1ae8a levé autour, l'entité du mot 0xc3ce14 marquée du code suivant, le mot 0xc1ae70 mis à zéro ; vrai,
           un point tiré du contact (00414a20, 00412850, non suivi) ; puis la chaîne « ConversationPath » (0x9146b0) cherchée
           par 005ed1b0 sur le mot 0xd13cb4. Lire la suite de 00507b10 dirait à quoi sert ce chemin ;
        c. **la ligne** : `FUN_0045f520` (`VueSurListe`, avec le filtre d'entrée `FUN_0041c3f0`, `Entre`) appelle le test
           `FUN_0056aee0`, **lu le 17.11** (`CCollisionBalayee::TestLigne` : le segment posé dans l'espace du modèle, coupé à
           la fraction donnée, la boîte du modèle, puis les sphères, les boîtes et les triangles, avec trois filtres de
           surface : le bit 6 des drapeaux saute 0xf, 0x10, 0x19, 0x34, 0x14 et 0x41, le bit 8 les mêmes sauf 0xf, le septième
           argument 0x41 ; **ce que désignent ces surfaces n'est pas lu**, à chercher dans surface.dat). Deux de ses primitives
           sont recréées : `FUN_00569240` (`LigneSphere`) et `FUN_00567640` (`LigneTriangle`, avec le plan `FUN_005648d0`,
           `PlanDuTriangle` : une ligne touche un triangle par ses deux faces). **Restent en arguments, non lues** : 00564d40
           (2 605 octets : le segment contre la boîte du modèle, c'est aussi le mode 2 de l'arbre, point 3), 00569460 (2 050
           octets : une ligne contre une boîte) et le parcours de l'arbre pour un segment (00561700, 78 octets, lue : elle pose
           le segment en 0xcf2194, le mode 2 en 0xcf217c, puis 00561080 et `FUN_005615a0` ; il lui manque le mode 2 de la
           descente 00561080). 00414c60 (90 octets, lue, pas recréée à part : n points posés par une matrice). L'appelante de
           `FUN_0045f520`, `FUN_00460f60` (`VueSurSecteur`), est recréée : la ligne sur les cinq listes d'un
           secteur, par les bits 1 (+0), 2 (+8), 4 (+0xc, **la liste des piétons**, la seule qui reçoive les six sphères et les
           octets 0xc1ae74 et 0xc1ae75), 8 (+4) et 0x10 (+0x10) des drapeaux ; la seule appelante de celle-ci est `00461d50`
           (2 444 octets, 34 appelants, non lue : elle dirait ce qu'est cette ligne, supposé la ligne de vue) ; les globales de
           `FUN_0045f520` (les octets 0xc1ae74, 0xc1ae75, 0xc1ae6c et 0xc1ae82, le mot 0xc1ae70, la table 0xc1aa64 et son
           compte 0xc1ae68, le code 0xc1ae88) n'ont pas d'écrivain connu, sauf le mot 0xc1ae70 (mis à zéro par 00507b10) et le
           code 0xc1ae88 (monté par `FUN_00563f30` et par le déplacement) : chercher qui écrit les autres. **Le plus court
           chemin vers quelque chose qui se voit dans une mission** : lire 00564d40 et le mode 2 de la descente, puis donner
           à l'outil une ligne de vue sur le monde (les triangles de la zone par `LigneTriangle`) ;
        Rien de cela ne change une mission tant que l'outil n'a ni lancer ni ligne de vue ;
     2. **le monde par placements** : le binaire balaie les bâtiments des secteurs, chacun son modèle posé par sa matrice et
        parcouru par son arbre (`CArbreCollision`, mode 1) ; l'outil a fondu la zone en un seul modèle et sa grille (`CVueMonde`,
        `Candidats`). Les deux rendent au moins les triangles proches : les contacts devraient rester les mêmes, aux égalités de
        fraction près (l'ordre des triangles change). À faire seulement si un écart l'exige ; l'échelle des placements (que
        `CollisionDuMonde` applique) n'a pas de place dans une matrice du binaire ;
     3. le mode 2 de l'arbre : `00561700` (80 octets, décompilé lu : elle copie 32 octets en 0xcf2194, mode 2) et `00564d40`
        (2 605 octets, un segment ou une boîte contre la boîte du nœud, non lue), appelées par `00569c70`, `0056ab80`, `0056aee0`,
        `0056b380`, `005e90a0` ; avec elles `00561080` serait entière et comptée. Aucun appelant n'est dans l'outil ;
     4. **composer `0046ca40` d'une pièce** (2 884 octets, de 0x46ca40 à 0x46d588 ; **lue en entier**, recréée par morceaux, pas
        au compte). Ses morceaux, tous dans `CVolProjectile` : le début jusqu'à 0x46cd98 (`Immobile`, `PartagerChute`,
        `CodeDeBalayage`, `BalayerSecteurs`) ; le recul de 0x46cd98 à 0x46ce6b (`Recul`, `Reculer`) ; la glissade de 0x46ce71 à
        0x46cf6a (`Glisser`, `TourDeGlissade` : au plus deux glissades par image, le troisième contact reste au recul) ; la part
        du projectile de 0x46cf6f à 0x46d2f6 (le rebond, la fléchette `Planter`, le frisbee `Devier`) ; la sortie de 0x46d2fc à
        0x46d588 (`PoserApresChute`, `Distance`). La boucle des contacts, lue le 13.11 (0x46cc20 à 0x46cf6f) : le compteur de
        tours est à [esp+0x20], le meilleur contact à [esp+0x68], le contact local à [esp+0xa8], la matrice d'avant le
        déplacement à [esp+0xd0] (c'est l'arg1 passé à `FUN_0046c970`) ; à chaque tour le code de balayage monte, la fraction du
        meilleur repart à FLT_MAX (0x9009b8) et les secteurs de la liste +0x178 sont balayés ; rien touché : la sortie. **Ce qui
        manque pour la composer** : l'angle que `FUN_0046b720(entité, &meilleur, angle)` reçoit pour un projectile contre un
        piéton (`00432830` sur le cap du piéton et `004331c0` sur l'opposé d'un vecteur pointé par ebp, **non identifié** : le
        relire dans le début de la fonction) ; `00443950` et `00469320` de la sortie (non lues) ;
     5. le départ du tir : `FUN_0065f050` (la vitesse de départ) est recréée et branchée (`CViseeTir::VitesseDepart`) ; reste
        `0065e880` (461 octets, **lue en entier à l'assembleur** le 13.11, séance 4, de 0x65e880 à 0x65ea4a, ret 4 ; pas
        recréée) : l'arme tenue (+0x1d0 du piéton), la position d'un os du squelette (+0x138) par `006c1030`, la douille
        « Muzzle » de l'arme (la chaîne 0x9146a8 hachée par `FUN_005fa7b0`, puis `FUN_00467c30`), à défaut (0, 0, 1) par la
        matrice du piéton ; puis `FUN_0041a850` avec le vecteur 0x1b65c3c. Lues avec elle : `006c1030` (80 octets, de 0x6c1030
        à 0x6c107d, ret 0x10 : une méthode à quatre arguments (squelette, rang, &sortie, arg4) ; sortie nulle : rend 0x16 ;
        sinon `006bf410`, puis la sortie reçoit la position +0x24 de la transformation et elle rend 0) et `006bf410`
        (255 octets : si le bit 0x100 du +0x98 du squelette est nul et que la table +0x14 existe, la copie des 0x34 octets de
        l'os dans [[squelette + 0x14] + 8] ; sinon l'os par `00464d50` sur le +0x94, sa rotation (méthode +4, un quaternion
        mis en matrice par `00413b00`) et sa translation (méthode +0), composées par `00406810` avec la transformation du
        parent ; trop d'objets manquent pour la recréer). **Bloqué** : le départ dépend de la pose animée (la main levée qui
        tient l'arme : point 1) et des douilles du modèle de l'arme, que l'outil n'a pas ; il fait partir le projectile du
        point du tireur (la règle supposée de la première image, `q.sorti`, est retirée depuis le 13.11, séance 3 : un
        triangle n'est touché que de face) ;
     6. ce que le contrôle `FUN_004d2290` laisse non suivi : l'autre vol de l'octet +0x15 de l'entrée (la fonction `004d1810`,
        non lue ; le mode de DAT_01b65c14 à la création), les déclencheurs (`006d7220` sur 0x20c7e98), le son du modèle
        (`00598030` sur 0xcf5dc4 puis `0059a710` avec 3 000, ou 8 000 pour « WFtBomb », DAT_00bf4394), l'effet +0xa8 de la fiche
        (lu par l'outil, non joué) ; le redressement de la matrice par `FUN_004d1560` (lue de 0x4d1560 à 0x4d1666) ; la matrice de
        la fléchette plantée (les fonctions `00415320`, `0041a460` avec -π et π, `0046a540`, puis `007014f0` et `00701650` sur la
        position) ; l'ordre du contrôle et du déplacement dans la boucle du monde (supposé : le contrôle d'abord, non lu) ; la
        vitesse angulaire d'un projectile (nulle dans l'outil). Le freinage, lui, est fait (la fiche est lue) ;
     7. les références d'entité dans l'outil : `FUN_00450730` et `FUN_00450780` sont recréées (`src/entities/References.h`), la
        réserve de maillons (le mot 0xc11d40, taille non lue) et le parcours qui remet les champs à nul quand l'entité disparaît
        (supposé, non lu) ne le sont pas ; l'adaptateur de l'outil a des `Lier` et `Delier` vides.
     **Essayé et écarté le 13.11, séance 3** (ne pas refaire) : lire les nœuds de l'arbre dans l'ordre du fichier (le parcours
     bouclait sans fin : `FUN_00561790` les remet dans l'ordre de la mémoire, voir `CArbreCollision::Donnees::Poser`) ; essayer
     tous les objets cassables de la carte à chaque pas (60 modèles écrits dès le premier tir de `1_04`, et autant de tests
     généraux par pas : l'outil prend la sphère englobante) ; attendre de la règle `q.sorti` qu'elle serve encore (retirée, `1_04`
     inchangée) ; chercher pourquoi deux modèles sur 772 ont des triangles que leur arbre ne rend pas (ce sont leurs données : une
     feuille d'un modèle de 12 triangles donne les rangs 2 573 et 2 574).
     **Essayé et écarté le 13.11, séance 2** (ne pas refaire) : lire `0056c770` sans ses pièces (il appelle 17 fonctions,
     dont `00575510`, `00576660` et `00575db0` de plus de 2 000 octets : elles sont toutes recréées, voir « Fait ») ; relire
     `0056c770`, `00469f70`, `00575510`, `00575db0`, `00576660`, `00576a00` (lus ; les plages sont dans le journal du 13.11,
     séance 2) ; donner au monde de l'outil ses boîtes comme des boîtes (`00576660`) : contre une sphère de rayon nul, les
     deux triangles de `CMondeCollision::AjouterBoite` valent la face (leurs sommets tournent déjà dans le sens du binaire,
     (v2 − v0) × (v1 − v0) sortant de la boîte) ; chercher un changement dans les missions par le monde : **aucun projectile des
     sept missions ne touche le monde** (les rebonds de `1_04` et de `1_03` aux briques sont sur des objets et des piétons), seul
     l'essai hors mission le touche. La normale d'un triangle du binaire est (v2 − v0) × (v1 − v0) (`FUN_004145e0` est a × b, la
     sortie en premier argument) et `00575510` ne teste un triangle que de face : un projectile qui arrive par l'arrière d'un
     triangle le traverse.
     **Essayé et écarté le 13.11, séance 1** (ne pas refaire) : composer `0046ca40` d'une pièce sans l'angle de
     `FUN_0046b720` (point 3) ; attendre deux liens du meilleur contact dans `BalayerListe` (le second, sur l'entité qu'il vient
     de copier, ne fait rien : `FUN_0045f0a0` sort quand c'est déjà elle ; l'ordre juste pour un contact gardé : le lien du
     contact local, le lien du meilleur par la copie, le délien du local) ; chercher un essai hors mission où le projectile
     retombe sur son tireur (l'outil n'a pas d'option pour tirer vers le haut : `--tirer` vise devant le joueur) ; relire
     `FUN_0046c4b0`, `FUN_0046a340`, `FUN_004761a0`, `FUN_00469f10` et la boucle des contacts de `0046ca40` (tout est lu, les
     plages sont dans le journal du 13.11). **Les tests se rejouent seuls** en 2 min 45 (`tests/construire_tests.sh`, qui compile
     aussi l'outil `lancer_lua`, puis `tests/sans_jeu.sh`) : une erreur de compilation de l'outil sort là, pas dans
     `construire.sh`.
     **Essayé et écarté le 12.11, séance 2** (ne pas refaire) : un `AddImage` de plus pour l'image du monde (la table de
     `CdStream` n'a que huit places, `MAX_CDIMAGES` : à 34,02 s de `1_04` l'arbre `Act/Props/pxTree.act` ne se chargeait plus ;
     l'image déjà ouverte est reprise dans la table par son chemin) ; compter le monde dès la première image du vol (le tir de
     73,36 s de `1_04` touchait à 27 cm le volume « treeclimbbranch » où se tient le joueur, la mission ne finissait plus) ;
     l'essai hors mission avec `--tirer` seul ou `--donner 303` (« le joueur n'a pas d'arme en main » : la bille ne se met pas en
     main ainsi). **L'essai qui marche** : `build/outils/lancer_lua 40 --mission 1_04 --sans-cinematiques --entrer
     _1_04_PARKING@10 --donner 302@15 --tirer @16.6` : la balle 302 part à 16,63 s, touche le mur « nogo_tschoolnop » à 17,06 s
     en (175,47, 9,63, 6,83) à 0,348 m par pas, le sol « fgrd_sc1b18 » à 17,36 s en (175,48, 8,16, 5,48) (« premier contact au
     sol »), et « est au repos » à 17,98 s en (175,48, 7,95, 5,48).
     **Les fiches de freinage** (« DodgeballPhysicsButes » de `Globals.cat`, relevées à l'essai) : par défaut, arrêt sous 0,0015 m
     par pas, × 0,998 dès 0,05 m par pas, × 0,985 en dessous ; BaseballToss (arme 302) et StinkBomb (309) ont ces valeurs ;
     CherryBomb (301, 311), bRocket (308), BouncyBall (325), RegularBall (329), Basketball (381) : 1 et 0,96 ; Wftball (331, 400) :
     0,995 et 0,98 ; soft (346) et RemoteCherryBomb (417) : 0,99 et 0,985 ; de genre 7 sans nom de fiche : 304 (la bille), 312,
     318, 320, 322, 343, 378 ; 346 et 400 nomment une fiche sans être de genre 7. **Les fiches de vitesse** (`FicheVitesse`) :
     toutes ont les champs 104, 108, 112, 116, 120 et 288 ; les bornes sont à −1 sauf un angle de 35° sur une fiche ; la
     dispersion est nulle sauf 0,07 sur la fiche « bRocket ».
     **Le compte** : `tools/avancement.py` prend dans `src` les `FUN_xxxxxxxx` **et** la forme `0x…` du premier octet d'une
     fonction : une fonction non recréée s'écrit sans préfixe (`0046ca40`).
     La table des noms de modèles est en 0xa136e8 (paires nom, adresse de la globale ; `FUN_0043f1e0` la lit, `FUN_0043f220` y
     écrit l'indice) : « dart » = DAT_00bf44dc, « Wfrisbee » = DAT_00bf439c, « WFtBomb » = DAT_00bf4394 ; elle nomme tout
     `DAT_00bf4xxx` comparé à un modèle (+0x10e).
     Puis, comme avant : **le balayage d'une explosion** (la fonction en 0x463b70 qu'appelle `FUN_004d2690`, puis `004629d0`, 2 427
     octets, non lue : qui est touché et avec quels dégâts) ; la marque d'une explosion par la surface du contact (+0x14c de la fiche,
     `FUN_004d2b40`) et la normale du contact dans l'outil (ses marques sont posées au point même) ; les volumes d'eau de
     `FUN_006d48d0` ; le départ du tir (la douille « Muzzle », `FUN_0065e880`) ; le genre d'un coup de projectile (+0x468, le 19e
     argument de `FUN_0047b810`) ; le contrôleur de `Locomotion` du lance-pierre qui va et vient entre `Idle` et son enfant #5ab79a15 à
     chaque image (`1_03`, après 138,04 s) ; ce qui reste supposé de la visée : le point de verrouillage +0x1dc8 que pose
     `FUN_00497d20`, le temps du verrou (+0x80 du composant de visée) et sa liste de candidats (`FUN_004d6dc0`), l'écrivain de +0x54c,
     la caméra de visée (`FUN_00662180`), le point d'une automobile (`FUN_006625f0`, l'effet 2dfx 0x11) ;
   - ce qui reste des entités qui suivent un trajet : leur orientation (`FUN_005eb910` : le cap et le tangage gardés, la rotation
     +0x1c … +0x28 que `FUN_005ec0a0` fait tourner, les angles du segment avec l'octet +0xc, `FUN_005ed570` et `FUN_00433340` ;
     l'outil ne garde que la position de ses CObject), `PAnimFollowPathSoundLoop` (0x5c3e70, la boucle de son +4), l'octet +0xd
     qui arrête l'entité quand sa rotation atteint sa cible, le genre 6 du rappel ;
   - ce qui reste de `1_07` : le dessin de la barre de santé
     et sa mise à jour, `PedSetEmotionTowardsPed` (`FUN_0048f080`, la table 11 × 11 de 0xa349e0, `PedGetEmotionTowardsPed`
     0x48ea70), `PedSetUniqueModelStatus` et `PedGetUniqueModelStatus` (le mot +0x5c du modelinfo : la colonne UNIQUE des .idb à la
     lecture, `FUN_004370d0`, puis le +0x5e recopié par `FUN_00522030` à chaque remise du jeu, `FUN_0042fa40` → `FUN_0051b6b0` ;
     d'où vient +0x5e n'est pas trouvé ; `F_FootballFieldThread` les juge des dizaines de fois par mission), `DoublePedShadowDistance`
     (0x5bb7e0 : l'octet DAT_00c93768), la liste de DAT_00bcd098 qu'épargne `AreaClearAllPeds` (`FUN_00424490`), l'échange social que `FUN_004906e0` arrête, les genres de `FUN_00477ab0` que l'outil ne suit pas (2, 3, 6 à 0xf) ;
   - ce qui reste de `1_06_01` : l'échelle (`/Global/Ladder/Ladder_Actions` et les marqueurs de `_LOWCORONA` et `_HIGHGROUND` : l'outil
     monte au transistor en ligne droite), les marqueurs du radar (`AddBlipForChar`, `BlipAddPoint`, `BlipRemove` : le pool de
     `CRadar`, `FUN_0054a460`, `FUN_0054a2c0`, `FUN_0054a7f0`, `FUN_0054a740`), la diffusion des placements (`CIplStore`, `FUN_00439220`)
     au lieu des entrées collectibles jugées à chaque image, l'objet visible des ramassages (`FUN_004453f0`), les autres genres de
     `FUN_00444ac0` (armes, munitions, santé) et la réapparition, l'historique de la manette hors du mode de l'arbre (`FUN_0053ae10`,
     `FUN_0053b1e0`), le don `Give_Seek` que le joueur quitte avant que le clochard joue `Receive` ;
   - ce qui reste supposé de `1_05` : le composant de visée des piétons de l'IA (le +0xa0 du +0x1c8 que posent `FUN_004d7890` et les
     pistes `SetTarget`, `TargetLock`, `GiveTargetToFocus` : l'outil prend le partenaire de prise pour cible des `PlayOnTarget`), les
     points de synchronisation des modèles (`FUN_00467c30`, FeetSync à la position de l'objet), l'arbre propre d'un objet animé à sa
     création (le départ `RandomLockState` de sa fiche, +0x70) et la descente de son contrôleur (`FUN_005f49a0` depuis sa racine +0x228),
     la vue et les zones interdites du relevé, `PedGetUniqueModelStatus` (0x5cdef0 : le mot +0x5c du modelinfo), les marqueurs
     (`AddBlipForChar`, `BlipRemove`), la barre de santé d'Algie, la ronde du préfet (`FUN_00472320`), le sol (la commande fait courir le
     joueur à 5,9 m de haut aux toilettes et au casier), la tenue de l'écran de fin (0,5 s jusqu'au signal `DAT_020c870b`) ;
   - les objets : les CObject vraiment créés par le chargeur des `.ipb` (son emplacement +0x18), leur modèle de collision au lieu de la
     sphère de 0,5 m, leurs effets et leur remplaçant (`FUN_004d0300`) ; les objets animés hors des déclencheurs des `.dat` (`PAnimCreate`
     0x5c4680, hors de l'index ; la section prop des `.ipb`, `FUN_00438d90`) : que l'arbre de la porte offre lui-même `PedPropActions` au
     joueur, que l'arbre de l'arbre (`pxTree`) le fasse grimper sans `--jouer`, que les portes animées jouent leur arbre (`Door.act`,
     supposé chargé) et leurs événements (`FUN_005b2df0`, `FUN_005b3030`), et `AreaSetDoorPathableToPeds` (`FUN_005eaf00`) ;
   - les ramassages : la fiche (`PickupData/<nom>`, BrickBute), la réapparition, `PickupCreatePoint`, la banque `Weapons/PickUpActions`
     jouée pour de vrai (PropPickup) au lieu de `--ramasser` ;
   - les classes de `AI.act` jugées derrière : `CheckWeather` (`#51223f18`, nommée par sa chaîne), `FactionScan` (`FUN_00600bb0`),
     `TargetFriendsAttacker` (`FUN_00601010`), `SpecialPoints` (`#66349158`, de `/Global/PlayerAI`), `PedVelocity` (`#53408a0c`),
     `AcquirePunishableTarget` (`FUN_00601780`), `InTriggerVolume` (`FUN_005ff8d0`), `TargetProp`
     (`FUN_0065c250`), `HitByPed` (`FUN_005fdae0`), `HasNodeCooldown` (`FUN_006064c0`), `PedSphereHit` (`FUN_00605af0`), `HitFlagClear`
     (`FUN_005fbfa0`), `AcquirePOI` (`FUN_00448a40`), `IsPlayerFatigued`, `WeaponEquipedSocket`, `TargetProjectile` ;
   - le composant de visée du joueur (+0x1c8, `FUN_004d88f0` à chaque image : la cible +0xa0, lâchée quand elle meurt par
     `FUN_004d7c30` → `FUN_004d6710`) et le piéton à terre que l'outil frappe encore (son `KnockOuts` recommence à chaque coup) ;
   - `PedSetHitRecordDamage` (`FUN_005c97c0` : l'emplacement 16 de CPed, le contexte +0x300 du composant, son objet +0x10, +0x38) ;
   - les pistes `EnableFightTokens` / `DisableFightTokens` (`FUN_00486960`, `FUN_004869c0`) et l'octet +0x1e25 du composant de combat ;
   - ce qui reste du choix d'une cible : la riposte (`FUN_00496ee0`), la conversation, les zones interdites (`FUN_0046ee60`) ;
   - le sol du monde (les collisions des `.col` posées par les `.ipb`, déjà lues par `outils/visite`) : les déclencheurs comme
     `_1_03_DAVISREGISTERHIT` sont plus hauts que les nœuds des trajets ;
   - ce qui reste supposé dans `CombatLoco` : le point valable (`FUN_006254c0`), la recherche de chemin ;
   - les sphères des os des coups (`FUN_005f8e20`) au lieu du demi-espace avant ;
   - les `SpeechTrack` sans tenue.

3. **Outillage : REA** (fork github.com/LiquidSnake0/rea, branche `delai-ghidra-reglable`, rebasée sur rea-agents 4.1.0 le 07.10 ; **à chaque séance, regarder les commits amont** : `git fetch upstream --tags` : délai Ghidra réglable, 15 min ; Ghidra 12.1.4 et JDK 21 dans ~/opt ; l’analyse de Bully.exe prend environ 6 min 30, à sauver en snapshot à la première ouverture ; **attention** : le snapshot de `close_binary` ne garde que les résultats de requêtes déjà faites (2,8 Ko, 0 entrée le 07.10), pas l'analyse Ghidra : chaque ouverture refait les 6 min 30, donc garder la session ouverte tant qu'on s'en sert) pour interroger Ghidra
   directement au lieu des exports headless. Prérequis : Ghidra 12.1.4 et
   JDK 21 en local (aujourd'hui Ghidra tourne en Docker). Garder l'index
   `export/index.sqlite` comme première source.
   - **État au 08.10.2026** : l'amont est passé à rea-agents 6.0.0 ; la branche se rebase
     toujours sans conflit dessus. La PR [morluto/rea#974](https://github.com/morluto/rea/pull/974)
     est ouverte ; un autre utilisateur confirme la même coupure à 330 s sur un PE de 64 Mo.
   - **Pourquoi chaque ouverture refait l'analyse** : le lanceur passe toujours `-deleteProject`
     à `analyzeHeadless` (`src/ghidra/GhidraLauncher.ts`), le projet Ghidra analysé est donc
     effacé à la fermeture. Piste proposée sur la PR le 08.10 : garder ce projet, repéré par
     l'empreinte du binaire, la version de Ghidra et les options d'analyse. Si morluto est
     d'accord, ouvrir une issue puis une PR séparée ; c'est l'autre voie que le point 4.

4. **Outillage : d'autres serveurs MCP à essayer** (repérés le 07.10.2026) :
   - **Ghidra avec projet persistant**, pour ne plus refaire les 6 min 30 d'analyse
     à chaque ouverture comme REA : [pyghidra-mcp](https://github.com/clearbluejar/pyghidra-mcp),
     [ghidra-headless-mcp](https://github.com/mrphrazer/ghidra-headless-mcp),
     [bethington/ghidra-mcp](https://github.com/bethington/ghidra-mcp) (200+ outils),
     [GhidraMCP](https://github.com/LaurieWired/GhidraMCP) (passe par l'interface).
     Test : rouvrir le projet de `~/Documents/bully-test` en quelques secondes,
     comparer avec REA sur `FUN_0060f350`.
   - **Le jeu en marche** : [x64dbg-mcp-server](https://github.com/duty1g/x64dbg-mcp-server)
     sur la tour Windows, point d'arrêt dans `FUN_0060f350` pour lire les vraies
     valeurs de TargetSync pendant une scène.
   - Écartés : IDA Pro et Binary Ninja (payants) ; agent-reach (scraping avec les
     cookies du compte, rien à voir avec la rétro-ingénierie).

## Fait

- La boucle des côtés de 00481f20 et cinq juges de conditions (22.12, séance 1 ; 7883afa, 64d86c9, 4875595, f8aa661, e4c9ee5,
  fc3b2fa, e2ce568, 1455711, 6f0ee26) : **la boucle des côtés** lue de 0x482456 à 0x4827f0 et recréée
  (CSolDuPieton::BoucleDesCotes, test_armes), appelée par l'outil puis **agissant sur le joueur** (il est repoussé des
  piétons qu'il touche ; 1_03, 1_05, 1_07 finissent de 0,20 à 0,76 s plus tard) ; **FUN_00485900** (le piéton quitte son
  meneur, CScriptPedPool::QuitterSonMeneur, test_scriptpeds) ; **PlayerInTriggerVolume** (FUN_005ff940) et **InTriggerVolume**
  (FUN_005ff8d0) jugées dans les missions (CDatPools::ConditionDansDeclencheur) ; **SpecialPoints** (FUN_005fdab0) et le
  comparateur entier **FUN_005fb850** (et FUN_005fbb50), **IsUsingDoor** (FUN_00606b00, gardée à -1 : la juger fausse casse
  1_02), **DamageFromBurningFire** (FUN_0065ab60, jugée) dans src/core/ConditionListe.h (test_actionbank).

- La réponse de 00481f20 au contact de la sonde du sol (21.12, séance 1 ; 774958e, 9bd25cb, 227ab08, feca965, ffd56d9,
  7e06da4, ed1df19, 8384e04, 2282817), lue à l'assembleur et recréée par morceaux (CSolDuPieton, src/peds/SolDuPieton.h ;
  test_armes) : **les deux sondes** (SondeDuSol, FUN_004747d0), **la pose au contact** (PoserAuContact, FUN_008dbf60 : le seuil
  0xc2b1a8), **la vitesse** (VitesseAuContact, FUN_004735a0, FUN_0088a490, FUN_004734b0), **l'atterrissage dur**
  (AtterrissageDur, FUN_00485930, FUN_0048be00, FUN_004255b0), **la montée et la matrice de la sonde** (Montee, MatriceDuSol,
  FUN_004125d0, FUN_008b5f90 : le balayage est vertical) ; dans l'outil, **le balayage des listes** FUN_0046c4b0 suivi quand
  +0x15f8 est levé (rien n'y touche) et **la sonde du sol qui agit sur la position du joueur** (1_05 : sur la citrouille de
  117,35 s à 117,71 s). Les temps des missions ne changent pas.

- La sonde d'un piéton, ses champs et son branchement en observation (20.12, séance 1 ; 7087642, 746ab0f, 3a8ae12, b374073,
  cfe3181, f94bd21, 88d386e, 1bd90f6, 619ea9e) : **l'état physique d'un piéton** posé comme les constructeurs de CPhysical
  (00468d40) et de CPed (FUN_0047ffe0) le font, porté par CScriptPed::physique (test_scriptpeds) ; l'étiquette fausse
  « FindPlayerPed » de 0x4ce410 retirée de Ped.h ; **le relevé des proches** FUN_0047a890 et la référence FUN_00478400
  (test_armes) ; **la méthode +0x78** d'une entité (FUN_0044bea0, FUN_004cf210, FUN_0044cbc0) et les effets d'une fiche
  (FUN_00512610, FUN_0050ec20) ; **les modèles 0xcf3124, 0xcf3128 et 0xcf312c** de 005712f0, avec FUN_0056e650 et FUN_005647d0
  (test_armes) ; **le relevé branché dans l'outil** (les proches du joueur au journal : 1_02, 1_03, 1_05, 1_07) ; **la sonde du
  joueur branchée en observation** : FUN_0047ab70 puis la sonde entière FUN_0047fdb0, avec la méthode +0xa4 (1_05 : la
  citrouille à 117,35 s ; +0x15f8 levé à chaque fondu ; FUN_0047af60 ne teste aucun piéton) ; FUN_004853e0 (MeneurEstJoueur,
  test_scriptpeds) ; **la matrice d'un placement** FUN_0046db50 avec FUN_00412ad0 et FUN_0046dbd0 (test_armes). Les temps des
  missions ne changent pas.
- Les appelées de la méthode +0xa4 de CPed (18.12, séance 2 ; bd75aed, a3197bc, bc481e4, c32af56, aa5c252, 63ea741), lues à
  l'assembleur et recréées, chacune vue dans un essai : **la poussée d'un CPhysical** par un contact (FUN_0046b880,
  CPousseePhysique::Pousser, src/entities/Poussee.h : J = −(1 + e) v Me, la force FUN_0046a690 et le couple FUN_0046a800 par
  FUN_0045d2c0 ; test_armes) ; **un piéton touché** (FUN_0047c980, CPietonTouche::Toucher, src/peds/PietonTouche.h : les
  drapeaux qui font compter le contact, le stimulus 0x12, l'événement de 005a47d0, le cri MaleHitVox ou FemaleHitVox ;
  test_armes) et **la bousculade du joueur** (FUN_0047c6d0, Bousculer : BUMPSHOVE à 0,28 et plus, SLIGHTBUMP entre 0,2 et
  0,28, la voix par l'octet +0x50 de la fiche) ; **les lignes d'un modèle contre un autre** (FUN_00569c70,
  CCollisionBalayee::TestLignes, avec FUN_004126b0, FUN_00414c60, FUN_00414b30 ; test_marche) ; **la vibration** (FUN_00738530,
  CManette::Vibrer, src/core/Manette.h, avec FUN_0050b5b0 ; l'appel de 0047ef50 a un quatrième argument, 1 ; test_armes) ;
  **le vecteur normé** (FUN_00429350, FUN_004786d0) et **les sphères d'un véhicule** (FUN_004ce410, FUN_004c0d70 : 8 quand sa
  place 0 est prise, sinon 5 ; test_armes). Rien n'est branché dans l'outil, les temps des missions ne changent pas.

- La méthode +0xa4 de CPed, le test d'un piéton contre une entité (18.12, séance 1 ; 04f6d52, 2c0d745, cce50f5, 52fa757,
  8f4d0ad, a056784, 98293b1). FUN_0047ef50 (3 672 octets) lue en entier à l'assembleur et recréée par morceaux dans
  src/peds/ContactPieton.h (`CContactPieton`) : **l'entrée** (Tester : la matrice du piéton redressée sur (0, 0, 1) par
  FUN_004134b0, les deux modèles dont 0xcf3124 pour le joueur, le code 10 ou 0xf, le test général FUN_0056c770, la référence
  du contact, arg5 qui pose +0x130c et +0x130d) ; **l'octet 0xc2b10b** (SansPietons : le modèle à deux sphères 0xcf3128, le
  piéton reposé, la normale +0x1898 ; FUN_00473cc0) ; **le contact de côté** (ContactDeCote : le contact +0x1864, +0x13a8,
  +0x7c, la vibration du joueur ; FUN_00424560, FUN_0040d9d0, FUN_0045d270) ; **le déplacement** (Deplacement : le piéton
  tenu par +0x148c et +0x16c8 ramené vers arg1, 0046b880 deux fois, la vitesse le long d'un mur ; FUN_00414340,
  FUN_0041a320, FUN_004121d0, FUN_0041a2f0) ; **la normale +0x188c et les compteurs** 0xc2b10c, 0xc2b114 (NormaleEtCompteurs) ;
  **la fin du joueur** (Fin : le modèle 0xcf3124 réglé par le rang de la sphère, la matrice de la marche, 00569c70 ;
  FUN_0041a420, FUN_00412880) ; et **FUN_0047a5b0** (Repousser : P − n (n · D(1 − f)) + 0,02 n, l'écart d'un piéton proche,
  0xc2b118). Tout se voit dans test_armes ; rien n'est branché dans l'outil, les temps des missions ne changent pas.

- La prise de 1_02 par les boutons : la garde « Controller », la piste JointDriver, la condition des sphères, les PlayOnTarget
  des nœuds exécutés et l'octet +0x217 ; la condition AIIsPlaying (16.12, séance 1 ; ed23dfa, 150d4d1, bb86c92, a460551,
  77b25b3). **La garde** (outils/lancer_lua.cpp, IATenueParLaManette, GardeManette) : WeightedRandom (FUN_00600b00, l'octet
  +0xc), Random (FUN_00600a50, l'octet +0xc) et stat (0x5ffff0, l'octet +9) sont fausses quand le contrôleur de l'IA du
  piéton joue le nœud du nom DAT_01b65288, « Controller » (0x617b66) : /Global/PlayerAI/Default/Controller pour le joueur ;
  une stat à octet +9 est maintenant jugée pour les piétons de l'IA. **JointDriver** (src/anim/JointDriver.h) :
  FUN_0060b1c0 (l'entité de référence par +0x58, l'entité contrainte par +0x60) et FUN_0060b2d0 ; 00612b00 lu ; les
  animations de MOT_CTRL.agr ont deux os (07Y180ROT : le second à (0 ; 0,7 ; 0), un demi-tour) ; l'outil tient le « dummy »
  du partenaire à cette place (TenirArticulations, AnimationMotCtrl). **Les sphères** (src/peds/SpheresPieton.h) :
  FUN_005ff1d0 (TargetRelativePedCollisionSpheres), FUN_004744e0, FUN_00432830, FUN_00432e60 ; le coup de pied au sol part
  par le bouton 2. **Les PlayOnTarget et ExecuteOnTarget des nœuds exécutés** (SurCible::porteur) et **l'octet +0x217 de la
  Collision** (le nœud +0x60 ajouté au lieu d'être joué), lus le 15.12 et gardés maintenant. **La commande de 1_02** : la
  prise, trois coups, la poussée, la seconde prise, la poussée et le coup au sol par `--tenir` (docs/missions.md).
  **AIIsPlaying** : FUN_005ff7c0 (CActionBank::IAJoue), FUN_005f46a0 relue avec ses trois arguments. 1 436 fonctions.


- La piste Collision avant la méthode du coup, la sonde d'un piéton, le glissement sur une pente, la phase à quatre tronçons
  (15.12, séance 2 ; 6cd65dc, 8196e49, f3236e7, 5e6899d, ebb842f, 32985d8). **La Collision** (outils/lancer_lua.cpp) :
  005f9e70 de 0x5fa2a5 à 0x5fa3db (le nœud +0x60 descendu avec les partenaires posés pour un temps, les deux refus, le nœud
  choisi joué tel quel par l'attaquant, 005f4490), les dix-huit arguments de l'emplacement 15 (le 7e, le nœud +0x70 de
  chemin +0x78 ; le 8e, l'octet 536 ; le 10e à 0), 0047b810 de 0x47c38f à 0x47c405 (le nœud de coup donné joué par la
  cible) ; vu dans l'essai de la prise de 1_02 (RcvWait à 54,12 s), aucune mission changée ; l'octet 535 lu, non suivi.
  **La sonde** (src/peds/Sonde.h, test_armes) : FUN_0047ab70 (les proches, sans code de balayage, le local jamais lié),
  FUN_0047af60 (les listes de rang 1 à 3 des secteurs, le code posé après les filtres du genre, le non-ordonné qui copie),
  FUN_0047fdb0 (les deux parcours, ou les listes 0 à 3 par 0046c4b0 avec +0x15f8). **Le glissement** : FUN_0047a130 et
  FUN_00472bf0 (src/peds/DeplacementPieton.h, test_animtrack). **La phase** : FUN_0072eec0 et FUN_0072ee60
  (src/anim/MotionTrack.h, test_animtrack). Aucun temps de mission ne change.

- Le relais du coup reçu, le lâcher de prise de PedReset, le pool des pavés de zones, la copie d'une pose (15.12, séance 1 ;
  58d707d, f39d414, d333e02, 24ee491). **Le relais au partenaire de prise** (0047b810 de 0x47c41d à 0x47c510,
  `RelaisAuPartenaire`, src/peds/CoupRecu.h) : les dix-huit arguments comptés, le partenaire reçoit le coup sans dégâts, le
  frappé pour attaquant, avant la descente du frappé ; billes (0xbf43e8, « bagmrbls ») et banane (0xbf4344, « Banana »)
  jugées par l'arme du dernier coup du partenaire et son +0x434 ; test_actionbank, aucune mission. **PedReset** (006162d0 lu
  en entier, 00477320 lue en entier, non comptées) : la piste lue par le contrôleur (`Remise`), le partenaire de prise lâché
  (`RemiseDuPieton`, `LacherPrise`) : 1_02 à 85,37 s, 1_06_01 à 37,88 s, 1_07 à 149,39 s, 1_05 à 175,43 s. **Le pool
  0xcf306c** (src/core/PavesDeZones.h) : FUN_0056eca0 (`NouvelleEntreeDuPool`), FUN_0056f6f0 (`AjouterPave`), FUN_005701e0
  (`ZoneDuPoint` : un seul groupe de quatre bits, bords compris, l'entrée 0 jamais lue) ; test_zones ; non branché.
  **FUN_006bcbd0** (`CopierPose`, au plus petit des deux comptes) et **FUN_006b4350** (`ElementsDeLaPose`) dans
  src/anim/AnimTrack.h ; test_animtrack. Lu et essayé sans être gardé : l'ordre des scripts et des piétons dans une image
  (0042fd60), et l'essai de la prise de 1_02 (voir le point 0 b). Temps inchangés.
- Le coup reçu par HitTreeBase et la parade cassée, MissionCanLaunch, le piéton sans sol, le saut (12.12, séance 3 ; 5fdb8c6,
  e82f686, a897b11, 1af32fa). **La fin de 0047b810** (`DescendreCoupRecu`, src/peds/CoupRecu.h ; lue de 0x47c40a à 0x47c56e) :
  sans nœud joué la descente de l'arbre, puis les pistes de la descente de HitTreeBase ajoutées ; l'outil y passe au lieu
  d'entrer dans /Global/HitTree. **--battre casse la parade** comme l'arbre le veut : Breaker (« si
  AttackerConditionGroup(MePlaying[HeavyAttacks]) », et « si TargetPlaying[HeavyAttacks] » dans Block.cat), le coup lourd par le
  bouton 2 tenu une demi-seconde (RELEASE à 0,4667 s, JAB avant 0,2 s) ; la poursuite d'un combat finit avec sa fenêtre. 18
  parades cassées dans 1_03, 8 dans 1_05, 3 dans 1_07 ; 1_05 à 180,44 s. **MissionCanLaunch** (FUN_005fcd90, l'octet +0x74c du
  gestionnaire, levé seulement par 006a8650 au lancement depuis le marqueur) : la prise de TrainingPlayer s'ouvre au bouton 3
  (essai de 1_02, la Collision de GrappleAttempt porte à 54,12 s). **Le piéton sans sol de 004812d0** (de 0x4813ab à 0x4815c4,
  `TesterSolDuPieton`, src/peds/Pose.h, avec FUN_0041a460, FUN_004301d0, FUN_00477660 ; test_marche ; non branché).
  **FUN_00476c20** (`SauteOuGrimpe`, src/peds/Nage.h ; test_actionbank) ; les seuils de la chute lus (2 et 0,4).
- Les hauteurs du sol et ce qui s'en sert (12.12, séance 2 ; 8e652bf, e1f7847, 6b4e032, 3f16d4f, 7985ff9, 05b53e0, 2553cb4,
  9853444). **FUN_00463560** (`HauteurDuSol`, src/collision/Sol.h) : la ligne verticale 00462870 (non recréée, un argument) de z
  à z − 100, le z du point plus **FUN_00473680** ((1 − n.z) × 0,43, `DecalageDePente`) ; **FUN_00463450** (le z du point, sans
  pente) et **FUN_00463350** (de z = 100 à −100, 20 sans sol). Dans l'outil, la ligne est `LigneVerticaleOutil` :
  `CMondeCollision::Sol` dans la collision de la zone, qui rend aussi la normale et la surface du triangle. **FUN_0048af70**
  (`PlacerAllie`, src/peds/Pose.h) : l'allié qui passe avec le joueur, 200 tirages au sol (1_06_01 à 3,50 s : les alliés 4 et
  5 à z = 6,18 au lieu de 6,5 ; 1_05 à 67,29 s : l'allié 7 à −0,00) ; **FUN_00473d10** (`PlacerAuSol`), **FUN_00465fc0**
  (−min.z de la boîte, −0 pour un piéton), **FUN_0051ae00** ; **FUN_005c74a0** (`PoserPieton`, PedSetPosXYZ et PedSetPosPoint :
  sous −20 le sol de FUN_00463350, le joueur par une demande de zone ; aucune pose sous −20 dans les missions). **LiquidLevel**
  (FUN_005ff7f0, dans le juge) ; **FindSurface** (FUN_00603560, FUN_004579c0, FUN_00432ca0 : `TrouverSurface`,
  `ChercherSurface`, `DirectionDuCap`, src/peds/Nage.h) ; **SeekToSurface** (la mise à jour FUN_00629400, non branchée).
  Lu sans refaire : le coup reçu par HitTreeBase réessayé, la parade qui l'arrête (point 0 a) ; 004812d0 de 0x4813ab à
  0x4815c4 (le piéton figé sans sol), 00481f20 autour de +0x1324.
- Les pistes ajoutées d'un nœud et leurs appelants (12.12 ; e5792e4, 8712e2a, 2b8ddb7, df86e48, c55d1a1, b4bc503, f06b3c4).
  **FUN_005f4960 / FUN_005f4580** (`CActionController::AjouterPistes`, `Lancee`) : les pistes d'un nœud rejoignent la liste
  en attente (+0x20) du contrôleur, sauf celles dont la description (+0x14, posée par 005fa7e0) est déjà dans la liste des
  lancées (+0x2c, où FUN_005f3fb0 range une piste à son entrée ; FUN_005f4110 l'en retire quand 0 <= +0x10 <= le temps).
  **La nage** (la suite de FUN_00475650, `NageDuPieton`, et FUN_005f3670, `CNoeudsGlobaux`, src/peds/Nage.h) : IsSwimming
  demandé à l'IA (FUN_005f3bc0 par `Demander`, la laisse lâchée), Swimming/Base ajouté, la santé tenue à 1, le plouf d'un
  saut (« Jump »/« JumpActions », l'octet 0xc2b1b4), +0x18d8 remis à 0. **PlayOnTarget est TargetPlayTrack** (le registre :
  « PlayOnTarget » 0x93b3b0 → 0064aa20, table 0x93816c ; « ExecuteOnTarget » 0x93a768 → 0064aec0, table 0x938314) : son
  lancement FUN_005f7c70 vise le partenaire de prise (+0x155c), le tient (FUN_004742f0, +0x1559), lui empile notre clé
  (FUN_005f3700) et lui fait jouer le nœud (FUN_005f48f0) ou, à l'octet 40, lui en ajoute les pistes (FUN_005f4a50) ; sans
  lui, rien et pas de nouvel essai ; **règle de l'outil gardée** : sans partenaire, la cible verrouillée (sans elle, 1_02
  échoue à 74,75 s). Dans 1_02, la clé du joueur empilée sur le bully à 57,06 s change 1 525 lignes après 68,47 s, la fin
  non. **Play** (PlayTrack, la mise à jour FUN_005f7be0, l'emplacement 3) : le nœud visé descendu est joué (ou ses pistes
  ajoutées à l'octet 40) ; aucune Play n'est mise à jour dans les sept missions. **La Collision d'une prise** (FUN_005f9e70,
  l'octet 533) pose les partenaires et +0x1500 (l'octet 534) ; aucune ne porte dans les missions. **La chute**
  (FUN_00473a70, `ChuteDuPieton`) : recréée, pas branchée. **OnVehicleOfClass** (FUN_00600630) : fausse sans véhicule
  (1_03 : le piéton 5 prend et rend les droits d'attaque de 43,66 à 47,09 s). Lus sans refaire : le coup reçu
  (0047b810 de 0x47c40a à 0x47c56e, le prochain chantier) ; 004ce540 (+0x1554, l'octet +0x1558).

- La sortie de l'outil qui changeait avec sa construction, et les commandes sans instants calés (06.12 ; 3e8ce91, 69f45c1,
  da1ac96, c2dee0a, 3417258, c38c7ff, b0e96cc). **La cause** (3e8ce91) : le journal des spawn du joueur (AppliquerLances) et
  celui de LANCER_IA reconnaissaient un contrôleur à son adresse ; un contrôleur de piste spawn détruit (lances.clear(),
  l.c.reset()) puis recréé à la même adresse en jouant le même nœud passait pour l'ancien. Mesuré : -O0, -O1, -fno-strict-aliasing,
  -ffloat-store et MALLOC_PERTURB_ n'y font rien ; GLIBC_TUNABLES=glibc.malloc.tcache_count=0 change 1_06_01 et 1_03 aux briques.
  Reconnus à leur rang de création (`CActionController::rangCree`, l'outil seul) : 24 parties sous trois dispositions de la
  mémoire, 0 ligne changée. **`--frapper`** prend le coup léger de l'arbre du joueur (TrainingPlayer dans 1_02), cesse à la
  santé minimale du piéton et n'appuie pas sans la manette : 1_02 (douze jabs, l'humiliation à 80 s, après HUMILIATEX à
  79,76 s : 114,94 s au lieu de 133,78 s) et la fin de 1_03 (Davis : 146,12 s au lieu de 148,90 s). **`--mitrailler`** :
  les tirs de 1_04 sur les jocks vus en séance, à tour de rôle, toutes les 0,14 s (61,25 s au lieu de 60,75 s ; exiger la
  séance à l'instant du tir faisait échouer 1_04, écarté). **`--battre`** : les bullies l'un après l'autre, le suivant dès
  que le premier tombe (1_05, 1_07, puis les vagues de 1_03). **`--entrer-dessus`** : la dalle de Davis dès que le joueur
  passe dans son contour (19,07 s).

- Le joueur hors des gestes de l'outil, PedVelocity, `--frapper`, le virage, IsOnSnow, l'eau (05.12 ; d734930, 79e1d96,
  0709ae3, 558de54, 2e46a29, 990132f, 17126ac, a5fc647, e81a8c4, faef9ea, 65fd96c, d09e6a0). **PedVelocity**
  (FUN_00604c50 : la vitesse +0x124 du piéton, sa composante z, sa norme ou son produit avec l'avant, comparés à +4 par +8 ;
  l'outil la mesure sur le déplacement de l'image d'avant, en mètres par pas). **`--frapper N@s1-s2`** (un jab à s1, s1 +
  0,6… tant que le piéton a plus de 0 point, jusqu'à s2) : les vagues de 1_03, 1_05 et 1_07. **La sortie d'une couche de
  locomotion** au fondu de sa piste (FUN_0060c890 : +0x48, 0,5 s'il est négatif) et **la règle du 26.11 retirée** : le
  joueur avance de ses animations, ses arrêts compris ; la manette se lâche à la distance voulue plus v × f / 2 et quand le
  piéton poursuivi meurt. **Toutes les pistes spawn du joueur** ont leur contrôleur (FUN_005f8860), hors arme en main.
  **Le virage FUN_00608220** lu en entier (`CDeplacementPieton::Virage`) et branché pour tous les piétons à piste
  Locomotion à l'octet 40 (le joueur tourne de 11,3° par image à 6 rad/s). **IsOnSnow** (FUN_00603510, FUN_00457e00 :
  l'hiver et une zone dehors, puis la surface +0x1be non lue). **L'eau** : l'octet +0x16cc (FUN_00475650 jusqu'à 0x4756c9,
  `TesterEau`). 1 395 fonctions recréées (9,2 % du code), 2 324 comprises.

- La rotation de l'image, sa source ; la partie perdue du joueur ; le sol de CPed::ApplyMoveSpeed (29.11 ; 5839cc3, 1d325bf,
  612d855, 04e17b6). **006b6900 lue en entier et recréée** (5839cc3 : `AgrRotationImage`, `AgrProduitQuat`,
  `AgrDeplacementRotation`, src/anim/Agr.h) : l'os ARROW, qAv et tAv par 006be250 à l'instant d'avant, qIci et tIci dans
  la pose ; au tour de boucle, (dernière − première) − tAv + tIci sans quaternion ; sinon le quaternion inverse(qAv) ⊗ qIci
  et la translation (dx, dy) tournée par l'inverse, dz gardé ; le joueur (MODELS\PEDS\PLAYER, haché 0x6b6f323) a deux
  tours de prise (GRAP_TURN_CW_GV 0x23f12ad6, GRAP_TURN_CCW_GV 0x44a81d7) faits d'un pas de 1,333 × la durée de l'image
  (00446720 rend la durée de l'image en ms : **pas un hasard**, ce que disait la suite) ; test_hxd : RUNSTOP180 composée
  sur ses 21 images, 180,0°. **Branchée** (1d325bf) : les enregistrements 0xc0 passent par elle sans condition sur le bit
  2 ; 006be730 : seule la couche de chaque rang reçoit l'adresse du quaternion (pas les gardées), sans poids, la dernière
  place l'emporte, copié x, y, z, w en [lecteur+0xa8] ; l'outil reprend le cap ; 1_05 +4,42 s, 1_07 +0,36 s. **La mort
  du joueur fait échouer la mission** (612d855 : `PartiePerdueDuJoueur`, FUN_004311e0, 006aa1a0, 006aa290, 006aa630 ;
  essai : 1_01 avec le nœud KOReactions du joueur). **Le sol** (04e17b6 : `CDeplacementPieton::Sol`, de 0x47d916 à
  0x47d9e8, invisible dans les missions : l'octet +0x16cc n'est jamais levé par l'outil).

- CombatLoco, FollowPath et la couche du joueur au pas des animations ; la rotation de l'image appliquée (26.11 ; b05fe50, 6163b33, d3dd722, 7eee480, 47b91b6, 42c969b, b307894, bfc16dd, ebcf1cd, 4a532a3):
  **CombatLoco** au pas des animations (b05fe50 : 1_05 réussit sans changer de commande) ; **le joueur prend sa couche de
  locomotion** (6163b33) : le spawn `../Locomotion` de Default_KEY/Default (Player.act) a son contrôleur (`LocomotionDuJoueur`,
  `ControleurDeLocomotion`), GlobalLoco y choisit Idle, Walk, Run et Sprint, dont la piste Locomotion est au rang 1 (le champ 64)
  et le lecteur la pose à ce rang ; supposé : hors des gestes de l'outil, le joueur n'avance pas de ses animations ; **les trajets
  FollowPath** au pas des animations (d3dd722 : Davis à 8,50 m/s ; les tirs de 1_04 posés sur la séance d'exercice de chaque
  jock, 60,75 s) ; la commande de 1_03 recalée sur le passage du joueur sur la dalle de Davis (7eee480 ; d3dd722 laissait le
  joueur mourir sans échec) ; **006be250 lue** (47b91b6 : l'instant borné à la durée, la dernière image à la durée) ; la
  rotation de l'image n'a pour source que 006b6900, pour les 553 animations aux bits 6 et 7 (42c969b) ; **la rotation
  appliquée** (b307894 : `FUN_00468300`, `FUN_00472cd0`, les branches 0x47d7df et 0x47d59e de `FUN_0047d510`) ; la méthode 36
  de CPed, `FUN_00473200`, la chute (bfc16dd) ; le journal des spawn du joueur indépendant des adresses (ebcf1cd) ;
  `FUN_00432bc0` recréée (4a532a3). Temps : `1_04` à 60,75 s, `1_05` à 181,70 s, `1_07` à 151,44 s, les autres inchangés.

- Le déplacement des piétons par leurs animations (25.11 ; 336c488, fe0a2c2, 6d39825, a73c445, 04564fe, 5fcacce, 547d8db,
  8a84f7a, 36d47ed) : **qui lit [lecteur+0xa4]** (piéton+0x1720, posé par SetModelIndex `FUN_004788d0` ; lu par
  `FUN_00473260`, la vitesse des animations +0x1708) et **CPed::ApplyMoveSpeed** (`FUN_0047d510`) recréés dans
  `src/peds/DeplacementPieton.h` (test_animtrack) ; le lancement et la fin de la piste Locomotion (`FUN_0060c890`) sur
  +0x1334, +0x1474 et +0x1484 : **la branche commune ne baisse pas +0x1334**, le piéton reste déplacé par ses animations ;
  la vitesse −1 n'est lue que par la cadence (vitesse naturelle × stat : 3,29 contre 3,29 m/s dans 1_05). Dans l'outil :
  chaque piéton qui joue un nœud avance du déplacement de son lecteur quand l'outil ne l'a pas déplacé à l'image d'avant
  (lignes « a avancé de ») ; les marches du pool, les courses du joueur, SeekEntityPosition et la laisse prennent ce
  déplacement pour pas (`PasDuPieton`) ; le déplacement d'une image prend la dernière clé à l'instant égal à la durée (les
  sauts d'une image, jusqu'à 3,17 m pour une place de C_PLAYER\RUN, disparaissent) ; la première seconde d'une couche
  confrontée au fondu d'entrée (67 lignes sur 128). Temps : `1_04` à 81,15 s (tirs recalés), `1_05` à 193,61 s (+13 s,
  Algie en laisse au pas de ses animations), `1_07` à 151,11 s, `1_03` à 148,96 s (aux billes 148,04 s).

- L'échelle du bassin, la mise à jour de la piste Locomotion et le déplacement que les animations rendent (23.11 ; 409343f,
  7c5e0a7, 91bf10f, 4cd1a6e, a8a8dc7, c6316b1, 4cf25b4, 8896234) : **l'échelle du bassin** est lue à ses deux sources (le
  réel +0x28 du descripteur de groupe vient du HXD, `FUN_006b2d90` ; la table +0xa8 du squelette vient de MXDs.MGR,
  `FUN_006b5710` ; la norme `FUN_0040df90`) et appliquée dans `PoserOs` (`EchelleDuBassinOutil`) : dans `1_04` à 73,36 s le
  bassin de JK2nd_Juri_GS passe de 0,810 à 0,915 m (× 1,129), dans `1_03` aux billes Peter est à × 0,894 à 122,63 s ;
  **la branche commune de `FUN_00613480`** est lue à l'assembleur (de son début à 0x613a01) : sa vitesse est exactement
  `PisteLocomotion::Vitesse`, et les 682 couches de locomotion prises dans les huit journaux passent par elle ; les octets 40,
  56, 57, 58 et 76 de la piste sont lus (recensement des arbres globaux dans `tests/test_actionbank.cpp` : 343 pistes) ;
  **le déplacement d'une place** (`FUN_006b45d0`, `FUN_006b4820`, `FUN_006b47b0`, l'os de `FUN_006b1910` ; `src/anim/Agr.h`),
  **l'évaluation sans pose** (`FUN_006bd150`, `FUN_006b48c0`, `CHxdFile::PremierPoids`) et **le mélange du déplacement dans
  006be730** (`CLecteurAnim::DeplacementDesRangs`) ; C_PLAYER\RUN rend 3,023 m par boucle (os 35, drapeaux 0x4e). L'outil
  dit ce déplacement pour chaque couche de locomotion, sur sa première seconde puis la suivante, contre la vitesse de la
  piste : 122 et 89 lignes dans les huit journaux, 84 des 89 à 5 % près (`1_01` : le piéton 1 à 1,37 m/s à 6,63 s contre
  1,38 m/s). Les sept missions gardent leurs temps.
- La couche de locomotion AM_MotionTrack, recréée et branchée, et l'évaluation de la pose (22.11 ; 4ec23cd, fc43b17, 3bea914,
  edee9f8, 82b128d, 15487f4, 0d3b7be, 3dd6f59, 7a44b13, 578e314) : l'instant d'une phase (`FUN_0072e690`), la tolérance
  (`FUN_00432910`), la direction tournée (`FUN_005fbe50`) ; **le trajet d'une animation** (`FUN_006b3cc0`, `FUN_006073a0`),
  d'où sort la vitesse naturelle ; la couche (table 0x94d2f8 : constructeur `FUN_00731470`, direction lissée `FUN_00730110`,
  `FUN_007315a0`, `FUN_00731ae0`), la couche qui mène un rang (`FUN_004741b0`), l'installation d'une couche construite
  (`FUN_006bcb70`) ; **sa mise à jour `FUN_00731b90`** (les deux entrées dont les seuils encadrent l'angle, le mélange +0x40,
  l'instant synchronisé par les marques, la cadence (v / nat) × stat pour la couche qui mène, les appuis des pieds) ; la
  piste Locomotion (lancement 0060c5b0 : rang au champ 64, fondu au champ 68, 0,5 s s'il est négatif) et la piste
  LocomotionEvent (`FUN_0060ec30` : efface l'appui, joue le son des champs 24 et 36) ; **dans l'outil, tout piéton dont le
  nœud porte une piste Locomotion a sa couche de locomotion** (`CLecteurAnim::AvancerMotion`) : lignes « prend une couche de
  locomotion », « reçoit son entrée n° … », « la locomotion du piéton N : … cadence … », « pose le pied », « le pas du
  piéton » dans les sept missions (`1_02` dès 2,18 s). L'évaluation de la pose : le mélange de deux poses (`FUN_006bcc60`,
  `CPoseMelange`), la boucle des rangs de 006be730 (`CLecteurAnim::OrdreDuRang` : les gardées de la plus ancienne à la plus
  récente, puis la couche, chacune à son poids et son masque), l'évaluation d'une couche (`FUN_006b9870`, `FUN_0072f440`,
  `FUN_006b9890`), l'évaluation d'une place (`FUN_006b6e50` : le bit 2 rendu à la place, `CLecteurAnim::Evaluer`). Le fait
  qui surprenait le 21.11 (une couche remplacée à l'image de son tour de boucle n'est pas gardée) tenait à l'évaluation qui
  manquait : elle rend le bit à chaque image. Le piéton 9 de `1_04` entre dans F_JOCKS\JOCK_JJ_IN à 74,02 s avec son fondu
  (« au poids 0.11 dans son fondu de 0.30 s depuis C_PLAYER\RUN à 0.49 s ») depuis le branchement (15487f4) : sa course
  est maintenant une couche de locomotion. Temps des sept missions inchangés.
- Le lecteur d'animations d'un piéton et les calculs de la locomotion (21.11 ; e736a9f, 7e3a4bc, 8a9581c, f846831, eda4026,
  3ac7401, 8362bdc, 0a1fd58, 8343759) : la place d'une couche avance d'une image (`FUN_006b2560` : la première image d'une place
  qui attend ne l'avance pas, la boucle, la fin) ; **le poids d'une couche monte et descend par pas d'image** (`FUN_006b26f0`,
  la fonction que le 17.11 cherchait : dt sur le fondu, linéaire) ; le lancement sur une place (`FUN_006b6570`) ; le lecteur
  d'un piéton, sept couches et sept listes de gardées (`FUN_006c05b0`, `FUN_006b9130` : neuf gardées au plus, la plus légère
  chassée, `FUN_006b5950`) ; la pose d'une couche neuve sur son rang (`FUN_006bcad0`) ; **chaque piéton de l'outil a son
  lecteur, mis à jour à chaque image** (`AvancerLecteurs`), et la pose des os le lit (141 lignes de `1_04` et 8 de `1_03` aux
  billes changent, aucun temps) ; une couche installée vide ses gardées (le début de 006be730). Pour la locomotion
  (AM_MotionTrack, mise à jour 00731b90, lue, pas recréée), dans `src/anim/MotionTrack.h` : la synchro de la marche
  (`FUN_0072eff0`, `FUN_0072edd0`), la mesure d'angle (`FUN_0072f2a0`, `FUN_00413c10`), le remappage (`FUN_0072f3b0`), la
  vitesse naturelle d'une animation (`FUN_00730340`) et la cadence (v / nat) × stat ; les champs 28 (seuil d'angle) et 32 à
  44 (quatre marques en secondes) de `LocomotionAnimationNew`. Sans appelant dans l'outil pour la locomotion : cela se voit
  dans `test_animtrack` (essais « Synchros », « Angles », « Cadences »).
- La suite de la pose des os et les tests du lancer et de la ligne (17.11 ; ab28724, 55edeea, 06d445d, 422c189, 2bb2df5, 3e14b3a, 53e2172, a1d0608, c2e9570, be9ac7a, b726155) :
  l'arrêt d'une piste Animation (`FUN_0060af80` : la couche 0 reste, un nœud sans piste garde l'animation du nœud quitté) ; son
  lancement (`FUN_00612360` : sept couches par rang, le masque seulement au-dessus de la couche 0) ; le nœud lancé par une piste
  Spawn anime le même piéton (le joueur sur l'arbre de `1_04` joue TREE\TREE_IDLE_B à 73,59 s) ; la sortie d'une couche
  (`FUN_006bd320` : le champ 56, à défaut le fondu de son masque ; dans MAINPED.HXD 43 masques à 0,3 s, « Conv » et
  « FlashLightAimHoriz » à 1 s, « FlashLightAimVert » à 0) ; l'animation d'un haché à plusieurs enregistrements (`FUN_006b1c00`,
  `FUN_00607610` : le premier dont le groupe est chargé) ; le joueur reçoit STAT_PLAYER (`FUN_0049b1b0` → `FUN_00478e30` : 200
  points de vie, la réserve de sprint à 60) ; puis, sans appelant dans l'outil et vus dans `test_marche` seulement : le test du
  lancer `FUN_00569f10` (`TestLancer`), le cadre du test d'une ligne `FUN_0056aee0` (`TestLigne`), une ligne contre une sphère
  `FUN_00569240` (`LigneSphere`), le plan d'un triangle `FUN_005648d0` et une ligne contre un triangle `FUN_00567640`
  (`LigneTriangle`). Les sept missions gardent leurs temps.
- La pose des os d'un piéton par son animation (16.11 ; a8047c3, 2279610, 8fe74e5, a63e1cc, b4b9baf, 2a276f8, 7a41f3c, a1c5244, 3ce9197, 0abb278) : l'outil lit l'animation que joue un piéton
  (les pistes Animation, HitAnimation et LocomotionAnimationNew que `CActionController::Pistes` recueille du nœud joué et des
  nœuds de ses Execute, `FUN_005f3e20` ; le temps de `FUN_0060ae00`, la vitesse fois la stat 0x14 sur 100 ; le .agr par
  `CHxdFile::Indice`, World.img ou Anim\), pose les os par ses rotations et le bassin par sa piste Root moins le trajet de la
  flèche (`PoserOs`), mêle l'animation quittée sur le fondu de la piste ou de l'enregistrement HXD (`FUN_006b6570`), pose les
  couches à masque par-dessus le fond (les poids des 46 masques de MAINPED.HXD, `FUN_00607340`), et joue la course
  (`LocomotionAnimationNew`, lancement `FUN_0060e240`). Dans 1_04, les jocks courent (C_PLAYER\RUN), sautent (JOCK_JJ_IN,
  JOCK_JJ_LOOP), reçoivent les billes (HIT_HEAD_JAB, HIT_KD_DROP sous BALL_HOLD masqué) et tombent (GROUND_BOUNCE_LEGSUP, le
  bassin à 0,18 m) ; des rebonds de billes changent de sphère, les coups au but et les sept chronos ne changent pas. Tests :
  `test_hxd` (les masques), `test_actionbank` (le choix des pistes et l'animation quittée).
- Le lancer, de sa construction à ses listes, et la déclaration de la moto (13.11, séance 5 ; e494b5c, 0b01249, e1ffb24, e62e584,
  11ce5ad) : `FUN_00465a50` (`SphereTouche`, de 0x465a50 à 0x465af1, 162 octets) est le test des sphères de `FUN_00563aa0`, celui
  de `FUN_00465bc0` sans la vitesse ; `FUN_00563f30` (`LancerSurSecteurs`, de 0x563f30 à 0x5641b8, 649 octets) remet le
  meilleur à FLT_MAX, prend les secteurs du carré de la sphère +0x24 à +0x30 du lancer (le bas borné à 0, le haut à 35 : une
  sphère hors du monde ne voit rien), monte le code 0xc1ae88 et appelle `FUN_00563aa0` sur les listes choisies par les bits de
  +0x20 (1 : +0, 2 : +8, 4 : +0xc, 8 : +4, 0x10 : +0x10), avec le rayon |fin − début| + rayon ; `FUN_00562f10`
  (`ConstruireLancer`, de 0x562f10 à 0x56315f, 592 octets, neuf arguments) construit le lancer et sa sphère, qui englobe la
  boîte du trajet élargie du rayon (centre au milieu, rayon la demi-diagonale) ; `FUN_0045ed40` (`FiltreDuChemin`, 36 octets)
  est le filtre du lancer de 00507b10 (une fiche de genre 1 au bit 0x80000 de son +0x28). Ce que cela corrige : +0x10 est la
  fin du trajet, pas une direction. `src/vehicles/Bike.h` : `FUN_0068e380` est cdecl et rend un rang d'os, les quatre nœuds
  de la moto (+0x784 à +0x790) sont des rangs (`int32`). Tout se voit dans `test_armes` ; aucune mission ne change.
- Le modèle de collision d'un piéton et les trois parcours qui le refont (13.11, séance 4 ; 0cb74b1, 3983d49, a24dc5a, fa14a47, dfb291e) :
  `FUN_00572680` (`CModelePieton::Construire`, `src/collision/ModelePieton.h`, lue à l'assembleur de 0x572680 à 0x572c78)
  refait pour un piéton le modèle unique du mot 0xcf3138 : six sphères de 0x14 octets (0xcf3160) sur six os du squelette, les
  rangs et les rayons pris dans la fiche FightCollisionButes du modèle (à défaut celle de Globals), ramenées au repère du piéton
  (`FUN_00412670`, `FUN_004130d0`, `FUN_00571280`, `FUN_00570e40`), une sphère englobante (`FUN_0056ea30`) et une boîte de
  (−R, −R, 0) à (R, R, R) (`FUN_005646e0`). La sphère 0 est sur le bassin, la 1 sur le haut de la colonne, la 2 sur la tête, la 3
  de nouveau sur le bassin (0,1 m), les 4 et 5 sur les mollets : `TestPieton` (`FUN_00469f70`) n'attend pas une sphère 0
  englobante, comme on le supposait. Dans l'outil, `TesterPieton` remplace les trois sphères de 0,35 m ; les os viennent du
  .nif du modèle, à la pose du fichier (supposé). `FUN_0068e380` (`CHxdFile::OsParNom`, `src/anim/Hxd.h`) rend le rang d'un os
  par son nom (« Jaw » 15, « Eyes » 18) ; l'outil nomme les os de chaque modèle. `FUN_00563aa0`
  (`CVolProjectile::LancerSurListe`), `FUN_0045f520` (`VueSurListe`) et le filtre d'entrée `FUN_0041c3f0` (`Entre`), dans
  `src/objects/Projectiles.h` : les deux autres parcours d'une liste de secteur qui appellent `FUN_00572680`, et
  `FUN_00460f60` (`VueSurSecteur`), la ligne sur les cinq listes d'un secteur (la liste +0xc est celle des piétons) ; sans
  appelant dans l'outil, vus dans `test_armes`. Dans `1_04` : le modèle de Gary à 17,36 s, ceux de dix piétons à 73,36 s et de Jimmy à
  73,59 s ; les 18 rebonds sur un piéton restent (sphères 5, 3 ou 0 selon le piéton), trois sur le piéton 8 un pas plus tôt ;
  dans `1_03` aux briques, trois briques sur le piéton 6 aux mêmes secondes (sphères 5, 0, 0). Temps inchangés.
- Les objets cassables par le test général, l'arbre de partition d'un modèle et son parcours, la règle de la première image du vol
  retirée (13.11, séance 3 ; 0bb2a89, 4a4056e, 6bf6fa4, 9fa2ffd) : dans `outils/lancer_lua.cpp`, le monde compte dès le premier pas (`q.sorti` retiré) ; un
  objet cassable est son modèle de collision posé par la matrice de son placement (`DonneesObjet`, `CVueObjet`, `TesterObjet`,
  `CObjetOutil::rot` et `echelle`), ses boîtes par `FUN_00576660`, son arbre s'il en a un, essayé seulement si sa sphère
  englobante croise le trajet ; le rebond prend la fraction et la normale du test général. `src/collision/Arbre.h`
  (`CArbreCollision`) : `FUN_00561690` et `FUN_00561790` (l'objet de 0x28 octets, la pose des nœuds dans l'ordre de la mémoire,
  la pile de 32 cases), `FUN_005616a0` (lu de 0x5616a0 à 0x5616ff), `FUN_00561750`, `FUN_005615a0`, `FUN_00564a00` (une sphère
  contre une boîte), `FUN_005641c0` (le carré de la distance en x et y, tout en float), la descente `00561080` (lue en entier,
  1 311 octets, modes 1 et 3). Vu : `1_04`, les trois vitres touchées sur leurs triangles (un arbre d'un nœud) ; `test_col`, les
  772 modèles à arbre, 131 022 triangles, 5 non rendus (deux modèles aux données incomplètes), en mode 1 comme en mode 3.
- Le test général de collision et le test fin contre un piéton, recréés, et le monde de l'outil branché sur eux (13.11, séance 2 ;
  6d9f73c, 31999a3, d06c50b, 6f0a057, 3358130, 99c4452, b554023, 58f2b05) : `FUN_0056c770` (`CCollisionBalayee::TestGeneral`,
  `src/collision/Balayes.h` ; lu de 0x56c770 à 0x56d970, 4 610 octets) avec les données d'un modèle (`DonneesCol` : les sphères en
  +0x0, les boîtes en +0x8, les sommets en +0xc, les triangles en +0x10, l'arbre en +0x14, les comptes en +0x1c, +0x1e, +0x1f) ;
  ce qu'il appelle : `FUN_0045d3b0`, `FUN_00414560`, `FUN_00413620`, `FUN_00413780`, `FUN_0056e530`, `FUN_00576a00` (deux
  sphères), `FUN_00575510` (une sphère contre un triangle, de face seulement) et ses pièces (`FUN_00414ad0`, `FUN_00414cc0`,
  `FUN_00574fe0`, `FUN_00575100`, `FUN_00575140`, `FUN_005751a0`, `FUN_00575260`, `FUN_00575310`, `FUN_00574dc0`), `FUN_00576660`
  (une boîte, face par face), `FUN_00575db0` (une face à quatre coins), `FUN_00574f90`, `FUN_00565ad0` ; `FUN_00469f70`
  (`TestPieton`, lu de 0x469f70 à 0x46a333) ; 57 vérifications dans `test_marche`. Dans l'outil (`outils/lancer_lua.cpp`) : le
  monde par le test général (`TesterMonde`, `CVueMonde`), `CBalayageOutil::Tester` par `FUN_0046a340` (`TesterCollision`), la
  surface de chaque triangle notée (`CMondeCollision::surface`) ; dans l'essai hors mission, la balle 302 traverse le mur «
  nogo_tschoolnop » (surface 0x41) et s'arrête à 17,85 s en (175,49, 12,66, 6,07) ; le projectile reçoit son modèle de collision
  (`SpheresDuProjectile` : la balle 302 une sphère de 0,055 m, la bille 304 de 0,025 m, la brique 311 de 0,129 m), le centre de la
  balle s'arrête alors à 5,5 cm au-dessus du sol.
- Le balayage d'une liste de secteur, recréé et branché dans l'outil des missions (13.11, séance 1 ; 0bfcdda, c4d4121, b25f6ee, 42d6883, 6b47b2f, 58f30bf, f54307f) : `FUN_0046c4b0`
  (`CVolProjectile::BalayerListe`, `EntiteBalayee`, `VolumeBalaye`, `src/objects/Projectiles.h` ; lue de 0x46c4b0 à 0x46c877, 39
  vérifications dans `test_armes` sur un monde d'essai) ; avant lui, tout ce qu'il appelle : les deux filtres d'un projectile
  (`FUN_004761a0`, `ProjectileIgnore` : le tireur n'est jamais touché ; `FUN_00469f10`, `VehiculeIgnore`), le ballon prisonnier
  (`FUN_006838d0`, `FUN_0067b0f0`, `FUN_00683a10`, `FUN_00680b60`, `FUN_0067b0b0`, `FUN_0067b100`), l'entrée de la table des projectiles
  (`FUN_004d3360`), la méthode +0xa4 d'un `CProjectile` (`FUN_0046a340`, `TesterCollision`, avec `FUN_00447290`), le centre
  (`FUN_00466b50`, `FUN_004660b0`, `FUN_0046d700`), `FUN_0051ae00`, `FUN_004ea210`, `FUN_00415e50` et `FUN_004153b0`.
  Le branchement dans l'outil (`outils/lancer_lua.cpp`, `CBalayageOutil`) : les projectiles de l'outil passent par
  `BalayerListe` au lieu de ses trois boucles (une liste par projectile et par image : les piétons, les objets cassables, le
  monde) ; le tireur n'est plus jamais touché (`FUN_004761a0`), au lieu d'épargné 200 ms ; le test lui-même reste celui de
  l'outil, supposé.
  La glissade de `0046ca40` (0x46ce71 à 0x46cf6a, avec le recul de 0x46cd98 à 0x46ce6b : `Reculer`, `Glisser`, `TourDeGlissade`,
  et `FUN_0041c390`, `PoserPosition`) : la fonction est lue en entier, recréée par morceaux, pas au compte. Les
  références vers une entité (`FUN_00450730`, `FUN_00450780`, `FUN_00465680`, `FUN_00465690` ; `src/entities/References.h`). Les sept
  missions gardent leurs temps.
- Le sol sous les projectiles de l'outil des missions (12.11, séance 2 ; 07037ca, db4c5c1, be1f0c4, d18b45b, fc34c3d, 2506278, 5bfab15) : `CMondeCollision::Trajet`
  (`src/collision/Marche.h`) et la collision du monde dans `AvancerProjectiles` (`outils/lancer_lua.cpp` : les 488 .col de
  `Stream/World.img`, les placements « inst » de la zone ; « le projectile N touche le monde (placement) en (…) », le premier sol,
  le repos ; l'option `--donner ARME@s`) ; la vitesse de départ d'un tir (`FUN_0065f050`, `CViseeTir::VitesseDepart` dans
  `src/peds/Armes.h` : la durée du vol tirée de la distance à plat, vingt essais contre les bornes +0x68 à +0x78 de la fiche, la
  dispersion +0x120 ; `1_03` aux briques finit à 147,97 s au lieu de 148,04 s) ; le freinage dans l'outil (la fiche
  « DodgeballPhysicsButes » de `Globals.cat`, `Freiner` avant `Controler` pour le genre 7) ; l'entourage du balayage du
  déplacement dans `CVolProjectile` (`FUN_0046c970`, `FUN_0046a920`, le début et la sortie de `0046ca40`, `Recul` à la constante
  exacte) ; le test des sphères (`FUN_00465bc0`) ; les trois filtres de piéton du balayage d'une liste (`FUN_004760b0`,
  `FUN_00476160`, `FUN_00476270`) ; la référence d'un contact (`FUN_0045f0a0`) et la règle des deux projectiles de même modèle
  (`MemeSens`, cosinus au-dessus de 0,866). Le balayage d'une liste (`0046c4b0`) est lu en entier, pas recréé : premier point de la suite.
- La physique d'un projectile dans le monde (12.11, séance 1 ; d37cc93, dbacaa5, 4c7b7c4, fb6074b, a181812, d61ab96, 4777fc2, 949c743, 698e156) : `CVolProjectile` dans `src/objects/Projectiles.h`. Le vol
  (`FUN_004494d0`, `FUN_004d1510`, `FUN_00469760`, `FUN_004d2160` : la gravité +0x230 × 0,008 par pas, le déplacement, l'unité de
  +0x124 = le mètre par pas) ; l'air (`FUN_004698c0` : 0,99999 puissance le pas) ; le repos (`FUN_00469a20` : onze images sous
  0,003 fois le pas) ; le rebond (la part du projectile dans `0046ca40` : le recul de 0,005, 0,75 et 0,75 contre un piéton,
  l'élasticité +0x164 sinon) ; la paire du contact (`FUN_0046b720` : ni le tireur du jeu 0xd, ni un projectile bas et lent) ; le
  contrôle (`FUN_004d2290`, `FUN_004d2090` : l'effet près du joueur, le choix du vol, l'échelle de la chute) ; la poussée (`FUN_004d1ec0`) ; le freinage et la mise au repos (`FUN_004cf350`, `FUN_0040df90`, `FUN_004cf190`) ; la fléchette qui se
  plante et le frisbee dévié (`Planter`, `Devier`, `FUN_004150b0` ; la table des noms de modèles 0xa136e8, `FUN_0043f1e0`).
  L'outil ne retire plus un projectile à son contact : `1_04` écrit vingt et un rebonds (les trois vitres à 17,52 s, 19,50 s et
  21,52 s), `1_03` aux briques trois. Les sept missions et leurs temps sont inchangés.
- Le haut du corps du lance-pierre qui repart, le choc, le contact, les explosions, la fin et les marques des projectiles (11.11,
  séance 1 ; 54c60aa, 4fe6762, 3ef9480, 61771cd, 857cb1a, c87c3d2, f5f9973, 74427aa) : le contrôleur d'actions qui se vide à la fin
  d'un nœud sans suite (`FUN_005f49a0`), la durée d'un nœud par ses seules pistes retenantes (`FUN_005f4230`) : `1_04` casse ses trois
  vitres au seul bouton 8 (17,56 s, 19,54 s et 21,55 s), `1_05` finit à 180,31 s et `1_07` à 150,88 s ; le choc d'un projectile
  (`FUN_004d3860`, `FUN_004d37d0`, `CChocProjectile`), son contact (`FUN_0046ad90`, `CContactProjectile`), la table des explosions
  (`FUN_004d2b40`, `FUN_004d2aa0`, `FUN_004d2690`, `FUN_004d92b0`, `CPlacesExplosions`), la fin d'un projectile (`FUN_004d45e0`,
  `FUN_004d3dc0`) et les marques d'impact (`FUN_00560f70`, `FUN_00560f10`, `CPlacesMarques`, les deux marques d'un bâtiment de
  `FUN_0046ad90`) ; les sept missions restent réussies.
- La visée du joueur en entier, la vie et le test d'eau des projectiles, la piste spawn qui meurt (09.11, séance 1 ; 198fc0b, ec11096,
  df3895b, 319d758, b8599fe, 304b947, 5184a36, b6fcc8c, 16aa299) : `PedSetProjDest` (`FUN_0048bd40`, `CDestinationsTir`), la source de
  la cible du tir (`FUN_00662a40`, `CViseeTir::SourceCible`, `FUN_004d7630`), le bouton 10 (`FUN_007386f0`, `FUN_0050c730`,
  `CManette`), le point devant le tireur (`FUN_0065ea50`), l'imprécision (`FUN_006626a0`, `FUN_0065eb40`, `FUN_004d5cd0`), la vie du
  projectile (`FUN_004d4c40`, `PedSetProjectileLifetime`), la piste spawn au contrôleur vide (`FUN_005f72e0`), le test d'eau et le
  fondu (`FUN_006d48d0`, `FUN_004d45e0`), `PedTargetPAnim` (0x5cfe50, `VerrouillerObjet`).

- `AreaClearAllPeds` branchée et la suite de 1_07 et des armes (07.11, séance 3 ; c60757f, 2a54c45, f5a14d7, 68ecb38, 9caccfa) : `AreaClearAllPeds`
  (0x5b7e70, `CScriptPedPool::AmbiantsAVider`, les commandes de `1_04` et `1_05` refaites), `PedClearHitRecord` (0x5cfde0),
  `PedSetMinEngage` (0x5cb790) et `EngageDistance` (`FUN_00602070`), `WeaponPlayerFireAutoTarget` (`FUN_00661ee0`, l'octet +0x1ec0
  du joueur), les décalages de visée de `WeaponFire` (`CViseeTir::DecalageVisee`, `FUN_00662760`).

- Les entités qui suivent un trajet, la visée et la table des projectiles (07.11, séance 2 ; d841781, a9e14ca, d9cc993, c07c7e0, 9944415, d06b095, 2f4706b, 74a7b18, 99dbfab) :
  `IsPlayerFatigued` (`FUN_005fc3a0`), l'avance sur une cible qui bouge (`CViseeTir::AvanceSurCible`, `FUN_0065ecb0`), la table des
  projectiles (`CPlacesProjectiles`, `src/objects/Projectiles.h` : `FUN_004d4590`, `FUN_004d3f60`, `FUN_004d3dc0`) et leur vie
  (`FUN_004d45e0`, `FUN_004d48a0`), le PathReference (`CReferenceTrajet`, `src/entities/SuiviTrajet.h` : `FUN_005ed750`,
  `FUN_005ed620`, `FUN_005ed6f0`, `FUN_005ed400`, `FUN_005ed470`, `FUN_005ec510`, `FUN_005ec760`), le gestionnaire 0xd13730
  (`CSuiveursTrajet` : `FUN_005eb880`, `FUN_005ebfd0`, `FUN_005ebd60`, `FUN_005ebee0`, `FUN_005ebf80`, `FUN_005ebbf0`, `FUN_005ebb50`,
  `FUN_005ebba0`, `FUN_005ec3a0`, `FUN_005ec0a0`), `PAnimFollowPath` (0x5c3b30), `PAnimStopFollowPath` (0x5c3d50),
  `PAnimSetPathFollowSpeed` (0x5c3c60), `PAnimGetPathFollowSpeed` (0x5c3ce0), `PAnimFollowPathReset` (0x5c3c00), le rappel des nœuds
  atteints (`FUN_005d9e70`).

- La suite des armes, deuxième partie (06.11, séance 7, et 07.11, séance 1 ; ca12e67, fa5abcb, 228e02d, 83e971c, 4542548, f6d6093,
  c408a7f, d24e491, 939d868) : le pas du contrôleur d'actions (`CScriptPedPool::PasDuControleur`, `FUN_004812d0`), la manette qui tient
  un bouton (`lancer_lua --tenir`, `FUN_005f3930`, `FUN_005f3720`), les réglages du tir (`CReglagesTir` : `FUN_0065d3f0`, `FUN_0065d430`,
  `FUN_0065d350`, `FUN_0065d160`), les dégâts du tir (`CChargeArme::Degats`, `FUN_00664710`), l'objet arme (`FUN_004da610`,
  `FUN_004d92c0`, `FUN_004da6f0`), `AttackTimerReset` (`FUN_006121d0`), `HasRangedWeapon` (`CInventaireArmes::ArmeADistance` et
  `MunitionsPour` : `FUN_00605a80`, `FUN_00486ae0`, `FUN_00486130`), `DetectProjectile` et `DetectGrenade`
  (`CScriptPedPool::VoitPoint`, `DetecterProjectile`, `DetecterGrenade`, `GrenadeAPortee` : `FUN_0048cf50`, `FUN_0048a300`,
  `FUN_0048a130`, les juges `FUN_00604410` et `FUN_00604380`), le haut du corps du joueur en contrôleurs à part
  (`CActionController::arbreDesLances`, `AppliquerLances`, la référence montée descendue à l'entrée, `FUN_005f5470`).

- La suite des armes, première partie (06.11, séance 6 ; a464efb, 3391c9f, 8fe559d, 671ceda) : la charge de l'arme (`CChargeArme` dans `src/peds/Armes.h` :
  `FUN_0065e7c0`, `FUN_0065e810`, la charge de `FUN_00661f10` et sa remise par `FUN_00664710`), les drapeaux des armes
  (`CInventaireArmes::PoserDrapeau` et `LireDrapeau` : `FUN_00661d40`, `FUN_0065bb20`, `PedSetWeaponFlag` 0x5cf090), la minuterie de
  mission (`src/hud/MinuterieMission.h` : `FUN_0043f600`, `FUN_0043f540`, `FUN_0043f560`, `FUN_0043f5a0`, `MissionTimerStartFixed`
  0x5c1ff0, `MissionTimerPause` 0x5c2090), `FaceTarget` des contrôleurs de l'IA par `FUN_00477ab0`.

- `1_07` se termine réussie à 151,47 s (06.11, séance 5 ; d4c9c00, 5e4adb0, c5a6b07, 03efeb4, 7d694fe, 168133b, e6381ce, c53b94e, f7687d6) : `PropTargetInteractive` (`FUN_00655110`, le relevé et le
  choix de `TargetProp` mis en commun), `PickupCreateFromPed` (0x5d0cc0, `FUN_00443d90` : `CRamassages::CreerDuPieton`), `PedHasAlly`
  (0x5cd730), `PedIsModel` (0x5c92a0), `PlayerUnequip` (`FUN_0055c780`), `PlayerSetPosSimple` (0x5d2bd0), `PlayerFaceHeadingNow`
  (0x5c7360), `PAnimDelete` (0x5c4930), `FUN_00477ab0` (`CScriptPedPool::CibleDeGenre` : `FaceTarget` et `SeekEntityPosition` vers
  l'objet visé et l'allié), la barre de santé secondaire (`src/hud/BarreSante.h` : `PedShowHealthBar` 0x5ca5d0, `PedHideHealthBar`
  0x5c6770, `FUN_00553690`, `FUN_00551380`, `FUN_005513b0`), `PedMakeMissionChar` (0x5ca890, `FUN_004770a0`), `PedStopSocializing`
  (0x5cdbf0, `FUN_00490f50`) ; `AreaClearAllPeds` (0x5b7e70) recréée dans src, pas encore branchée.

- `1_07` va jusqu'à la porte du garage (06.11, séance 4 ; 1054924, bebd02c, de6c457, 6fcb4cb, d6444c1) : `PAnimCreate` (`CObjetsAnimes::CreerParScript`, la matrice et
  `FUN_0044cd20` sans les conditions de `FUN_00416540`), `PedFindInAreaObject` (0x5d0a30), `CreatePersistentEntity` (0x5bd090 : les
  modèles panm en objets animés sans déclencheur, `CObjetsAnimes::CreerPersistant`, les autres en CObject) et `DeletePersistentEntity`
  (0x5bca50), les marqueurs du radar (`src/hud/Marqueurs` : les 300 traces de CRadar, `FUN_0054a460`, `FUN_0054a2c0`, `FUN_0054a7f0`,
  `FUN_0054a740`, `FUN_00548aa0` ; `AddBlipForChar`, `BlipAddPoint`, `BlipAddXYZ`, `BlipRemove`).

- `1_06_01` se termine réussie à 61,81 s (06.11, séance 3 ; ef92311, f492186, dda40f8, 469ff55, e9c2865, d9701dd, 492c182, 1412b5e, 261b63d) : le gestionnaire des collectibles (`src/objects/Collectibles` :
  l'objet 0xbceb50, `FUN_00428bf0`, `FUN_004287a0`, `FUN_00426080`, `FUN_004288c0`, `FUN_00428ba0`, les fonctions Lua `Collectibles*`),
  les objets du joueur (`CObjetsJoueur`, DAT_00cf0060 : `FUN_00541ae0`, `FUN_00541c10`, `FUN_00541cb0`, `ItemGetCurrentNum`,
  `ItemSetCurrentNum`), les ramassages dans src (`src/objects/Ramassages` : `FUN_00443af0`, `FUN_00443e90`, les bits de +0x46), les
  collectibles des placements (`FUN_00438790`, la population `FUN_004a0130`, `FUN_0049f2f0`, `FUN_00445640`), la prise au contact
  (`FUN_00445970`, `FUN_00445710`, `FUN_00444ac0` pour les objets), `ObjectRemovePickupsInTrigger` (`FUN_004448c0`), l'historique des
  boutons (`src/hud/ButtonHistory` : `FUN_0053abb0`, `FUN_0053ad50`, `FUN_0053b2e0`, `FUN_0053b370` dans le mode de l'arbre,
  `FUN_0053c250`, la piste `ActionRegisterButtonHistory` et `FUN_0053b340`), `PAnimRequest`.

- `1_05` se termine réussie à 185,20 s (06.11, séance 2 ; 33048d4, 40d3c33, 6a129cc, 477c762, ab53885, ce870cc, 910cf23, b6527da,
  bae6062) : les objets animés des déclencheurs (`src/objects/ObjetsAnimes` : `FUN_00416540`, `FUN_0044cd20`,
  `FUN_00416490`, la fiche PropButes de `FUN_00520460` et `FUN_00729b70`, `CActionBank::ButesCherche`, `AreaRegisterAnimProps` vide),
  `PAnimExists`, `PAnimSetActionNode` (`FUN_004ef1f0`), `PAnimSetPropFlag`, `PAnimGetPropFlag`, le contrôleur figé de l'objet, les pistes
  `PropFlags`, `PropSetPedAction`, `Sync`, `PropInteract`, les conditions `PropFlags`, `PropPedIsUsingMe`, `PropModelID`,
  `PedConditionGroup` et `TargetProp` (`FUN_0065c250`, le relevé `FUN_004989f0`, `FUN_00497e90`, le choix `FUN_004979b0`), l'écran de
  fin (`src/hud/EcranDeFin.h`), les objectifs de mission (`src/hud/ObjectifsMission.h`), le nœud `Run` des missions et les pistes
  `Script` à un nombre (`FUN_006abf20`, `FUN_006ab510`, `FUN_006851a0`), `PlayOnTarget` qui attend sa cible (`FUN_006615f0`), les
  portes animées (`FUN_004eebc0`, `FUN_004eed70`, `PAnimOpenDoor`, `PAnimCloseDoor`, `PAnimDoorStayOpen`, `PAnimIsOpen`, les portes
  nommées par leur objet) ; `1_06_01` attend le joueur dans `_FIGHTINGAREA`.

- `1_05` va jusqu'à sa troisième étape (06.11 ; fc7617d, e4918b5, cc43ab6, f1538a0, a147a19, 167fc76) : les rondes des préfets
  (`src/peds/Patrouilles` : le gestionnaire `DAT_00c2b034`, `FUN_004720e0`, `AreaDisablePatrolPath` et ses voisines, `DATUnload`),
  `PedIsHit`, le groupe des alliés (le meneur +0x2f4, le suiveur +0x2f8, `FUN_00485fa0`, `FUN_00485880`, `PedRecruitAlly`,
  `PedDismissAlly`, `IsAllyFollower`, `IsAllyLeader`, `IsTargetAlly`, `HasAllyState`, `HasAllyMorale`, `AllyLeaderConditionGroup`,
  `AllyFollowerConditionGroup`, `AllyIsInCombat`), la piste `TetherLoco` (`FUN_00627fc0`, la place `FUN_00485490`), les alliés qui passent
  les portes (`FUN_0048b970`, `FUN_0048af70`), `PedSetMissionCritical` et le rappel critique (`FUN_004782a0`), `PedFindInAreaXYZ`,
  `SoundStopCurrentSpeechEvent`, `PedRestrictToTrigger`, `PedSetInfiniteSprint`, `PedCanTeleportOnAreaTransition` ; `--courir`.

- `1_04` se termine réussie à 81,05 s (05.11 ; 21d2552, 493e338, 04c5ba0, 40fba0d, 530271b, 082a5d4, 7430472, 61114d6, e0d8e5e) :
  `PedGetOffsetInWorldCoords`, `PedFaceHeading`, `PedSetStationary` ; les types des armes (les fiches ObjectButes de Weapons/Info,
  `FUN_0050eaa0`, `WeaponGetType`) et l'inventaire (`ms_pPool654`, `FUN_0045cb70` … `FUN_0045cf70`, `src/peds/Armes`) ; l'arme en main
  (`PedSetWeapon`, `PedSetWeaponNow`, `PlayerSetWeapon`, `PedGetWeapon`, `WeaponEquipped`…, les pistes `PropSetDesired`, `PropGetDesired`,
  `PropAttach`, `PropDetach`, `PropSetInTransition`, le HUD des armes, onze conditions) ; les projectiles (`WeaponFire`, `FUN_0065f050`,
  les fiches ProjectileButes, les marques, `ObjectNumProjectileImpacts`) ; les objets cassables (les entrées spec des `.ipb`, object.dat,
  `RegisterHashEventHandler`, `PAnimDestroyedByPed`) ; les arbres des objets diffusés depuis Stream/World.img (`pxTree.cat`) ; les
  gestionnaires globaux (`RegisterGlobalEventHandler`, les événements 7 et 1) ; `PedGetLastHitWeapon`, `PedGetWhoHitMeLast`, les
  ramassages (`PickupCreateXYZ`, `GetPointListSize`), `PedCanSeeObject`, la minuterie de mission ; `--arme`, `--viser-objet`, `--tirer`,
  `--ramasser`. **`1_03` finit aussi aux briques** (148,04 s) et **`1_02` par son vrai chemin** (132,92 s) ; `1_01` à 10,46 s.

- `1_03` se termine réussie à 148,90 s (04.11 ; 4bad48f, f6ffb2a, 8858b63, 83d005d, 2d90228, efb107a, 56e2e07, 7d48737, 85ab5d8) :
  les gestionnaires des événements des déclencheurs (`RegisterTriggerEventHandler` 0x5bbfa0, `SetNumberOfHandledTriggerEventObjects`,
  `AreaSetTriggerMonitoringRules`) et leur suivi à chaque image (`FUN_006d6f60`), la piste `Script` (`FUN_006851a0` : la porte du
  garage appelle `cbDoorOpened`), les arbres du joueur (`/Global/Player`, `/Global/PlayerAI`, `FUN_00484d10`), `PlayerSetControl`
  (0x5d12f0 : la manette coupée, +0x1e90), la laisse (`PedSetTetherToPoint`, `IsTethered`), `PedIgnoreStimuli` et
  `SetAmbientPedsIgnoreStimuli`, l'état des portes (l'objet 0xc3b808), `IsSocializingWithPlayer` et `TargetedByPlayer` : avec la
  riposte de l'outil, les vagues de `WaveInit`, les deux portes, Davis sur ses tonneaux, `CutsceneDavisBegs` et `MissionSucceed` ;
  **`1_02` reste réussie à 124,97 s**, `1_01` à 10,46 s.

- Le bully 5 de `1_03` frappe par son arbre (03.11 ; cbf3095, 1d2506a, 0372668, 925d09f, 45b2db1, ad3d979, 888d4c3, e3d11ce,
  1148862) : les arbres du modèle posés à la création (`FUN_00484d10`, le modelinfo +0x64 … +0x70), 26 classes de conditions de
  `AI.act` (véhicules, lieu et rôle, état global avec `EnterNIS` / `ExitNIS`, les dernières avec la piste `SetActionTimer`), les
  droits d'attaque (`FUN_00486c40`, `IsTargetAttackRightsTaken`), `stat` et son tirage (0x5ffff0), les dés des contextes
  (`WeightedRandom`, `Random`, `RandomDiceRoll`, le tirage de l'image +0x1748), les jetons de combat (`FightToken`, `FUN_00486e40`) et
  les piétons proches (`FUN_0047d1d0`) : **`1_02` reste réussie, à 124,97 s** avec dix-huit jabs ; dans `1_03`, le joueur, qui ne
  riposte pas, meurt sous les coups des bullies 1 et 5 à 101,31 s.

- `1_03` jusqu'au garage (02.11 ; 860a312, 126b5b0, 958b996, 69a6217, d2a992b, a7edecd, e5c2942, 37ada88, 41fbf52) : `--suivre`
  et `--viser`, `PedSetPosPoint` (l'origine d'un piéton est à ses pieds, `FUN_005712f0`), `PedFaceObject`, `PedFaceObjectNow`,
  `RegisterPedEventHandler` et le coup reçu (`FUN_005b2190`), `PedClearObjectives`, `PedAttackPlayer`, `PedMakeTargetable`, les
  actions des nœuds de trajet (`FUN_0062e780`), `PedOverrideStat`, `PedSetFlag`, les attitudes (`CAttitudeSet`,
  `CVariableAttitudeSet`) et le respect des factions, le choix d'une cible par l'IA (`FUN_004992a0`) : **`1_02` reste réussie à
  121,94 s**, `1_03` va jusqu'au garage.

- La mort, les dernières conditions et le suivi de trajet (27.10, nuit, 2 ; bd5a363, fb991db, 01693c4, 082a35e, 474710f, 9befc54,
  e40e7a5, 82d730e, 40241d1) : la piste `Death` (`FUN_00479110`) au lieu de la santé nulle, `ParametricTime`, `PropTargetInteractive`,
  `MissionUnlocked` et `MissionForceCompleted`, `HitTime` à -1 sans coup, la vue (`FUN_0048d320`), `DamageTarget`, `tests/test_surface`
  réparé, `PedFollowPath` et la piste `FollowPath` (le rayon de 1 m, `FUN_0048c430`) : **`1_02` reste réussie à 121,94 s**, `1_03`
  joue sa poursuite d'introduction.

- La vitesse de l'IA et la parade (27.10, soir ; 5e778b1, 9d2108e, 85a3bd9, 0d5f9fc, 70ebb21, 7c260a7, 36fca42, 379089e, 004063b) :
  les entrées vidées (`FUN_005f38e0`, `IDLE`, la garde `FUN_00484490`), la vitesse de la navigation (`FUN_005e4a60`), l'arrêt de
  `CombatLoco` au petit rayon et ses quatre sous-états (`FUN_0062e120`), la course de `RunStart` établie (il n'y en a pas), les boutons
  des piétons de l'IA (`ActionRequest` = `FUN_005fd570`, la piste `FUN_006260d0`), `SetWeaponInfo` et `WeaponNeedInit`,
  `ConversationActive`, `OnMission`, `MissionCond`, la garde-robe (`PedIsInOutfit`), `AttackerConditionGroup`, la fin demandée par une
  `Opportunity` prise : **le bully pare, `1_02` reste réussie à 121,94 s** en quinze jabs.

- Les conditions du 27.10 (1a93702, c2d4361, 435c68a, 49ca373, 786e4c3, 79bece1, 30ac742, 0678b57, 2e9d430) : le HUD (48
  composants, `HudComponentVisible`), `CollisionStart` (+0x4e5, jamais remis à 0) et `AttackPhase` (la phase +0x71c et son
  échéance, `FUN_005f9480`, `FUN_005f9e70`, `FUN_005f8240`), les manettes et `Controller`, quatre conditions d'armes, l'état social
  (`IsSocialStateWait`, `IsSocializing`), la vitesse de `CombatLoco` par le pas (`FUN_00625970`), le gestionnaire de caméras
  (`CameraActive`, `CameraInWidescreen`), `AttackTimer` et `Attacked`, `FightClass` et `RangeToFocus`. **`1_02` reste réussie à
  119,03 s**, le bully gagne sa zone en `Sprint`.

- Les références montées (26.10 ; 1c47e48, 69a6f31, d514cc1, d8c1143, 48dc774, f35ee03, 5a1c5c7, dae1733, 00ee22f, de1f206,
  e036e1a, 53b5636) : `FUN_005f6960` et la table des parents (`FUN_005f6800`, `FUN_005f6290`), `DAT_01b649dc` = `Global`, la
  clé = le nom de l'arbre de tête (`FUN_005f4e40`) ; la pile du contexte (`FUN_005f36d0`, `FUN_005f3700`) ; `LuaCond` par
  `NSCall` dans l'espace de noms ; le type et le sexe des piétons (0x90e7d0, +0x1310) ; l'intention de mouvement (+0, +0x1c ;
  `FUN_005c6180`) ; le chapitre et la saison ; seize conditions. **`1_02` reste réussie à 119,03 s**, le bully frappe pendant
  la leçon de parade (31,12 à 42,60 s).

- Les arbres de l'IA (23.10, nuit ; aa2b85d, cf1c182, fccc685, b5f3ef3, 4d2d23f, e9205d8, 495f738, a287497, fc9349b) :
  `LuaCond` lue par `lua_tonumber` ; la file des objectifs et `AttackPedObjective` (`PedAttack`) ; le contrôleur de l'IA
  (`PedSetAITree`, `FUN_00484290`, `FUN_00484490`) et dix-huit conditions ; les pistes `ManageTargets` (mise à jour
  `FUN_00627420`, qui donne le groupe d'humiliation), `CombatLoco`, `ActionNodeRequest` (l'intention +0x254), `spawn` (un
  contrôleur propre), `ClearCurrentObjective`, `FleeObjective` ; les zones de combat (`PedJoinCombatZone`) ; l'octet +8
  qui retient un nœud (`FUN_005f4230`) ; les contrôleurs d'un piéton supprimé ; les coups de face. **`1_02` reste réussie,
  à 119,03 s**, avec le vrai comportement de l'IA à la place du geste `PedAttack`.
- L'humiliation de `1_02` (23.10, soir ; 9985800) : le groupe d'humiliation (+0x200 du composant social en +0xb44,
  `FUN_0048e790`, `FUN_0048f5d0`, `FUN_004925d0`, `FUN_00492950`, `ManageTargets` `FUN_00627420`), `HumiliationGroupIs` ;
  les conditions propres des `Opportunity` (le champ 60 par la seconde table de renvois), `ActionNodePlayTimePast` ;
  `CAnimGroups` et `AnimationGroupLoaded` ; `SpeechTrack` / `SpeechStartTrack` / `IsSpeechPreloaded` ;
  `TargetRelativePosition`, `FaceTarget`, `SeekEntityPosition`, `spawn` ; un `Execute` ne retient pas son nœud,
  `PedFlags` jugée (9128f8f) ; l'objet de porte (+0x394) posé par `ActivateDoor`, `PropAttemptDoorTransition` et
  `PropAnimation` `OPEN` (docs/zones.md). **`1_02` se termine réussie à 119,13 s.**
- Les coups blessent (23.10) : `Execute` dans le contrôleur (`FUN_005f7070`, `FUN_005f3e20`), le relevé du coup
  (+0x408) et `FUN_0047b810`, `DamageHandle` (`FUN_0060fc70`), `SetHealth` (`FUN_00627500`), `SetPedFlags`
  (`FUN_0060f8e0`), `SetTargetAsGrappleTarget` (`FUN_0062a580`), `HitAnimation`, l'arrêt des `Opportunity`
  (`FUN_005f7440`) ; pedstats.dat dans les piétons (`FUN_00478e30`, `FUN_00472ff0`) ; onze conditions (`HitTime`,
  `stat`, `Health`, `IsHealthAtHumiliationLevel`, `CharacterSize`…) ; `1_02` jusqu'à `1_02_HumiliateHim`.
- Les passages par les pistes (22.10, troisième séance) : chemins relatifs (`CActionBank::Relatif`), `Opportunity`
  (`FUN_005f7d70`, `FUN_005f7440`, `FUN_005f3bc0`, tirage `FUN_00465910`), `OpportunityRandomLatch` (`FUN_005f7510`,
  `RandCrt`), `Sequence` (`FUN_005f7030`), `PlayOnTarget` (`FUN_006615f0`) ; comparateurs `FUN_005fb750` et état des
  boutons `FUN_005fd650` ; la fin de la leçon de prise de `1_02`.
- Les conditions des nœuds d'action et le contrôleur (22.10, seconde séance) : `ConditionGroup` (seconde table de
  renvois), données des .cat gardées, inclusions `i`, `EvaluerListe` (`FUN_005fb9b0`), `CActionController`,
  `ButtonHistory` (rappels), `lancer_lua --demander` / `--sequence`.
- Le contrôleur d'actions (`FUN_005dc040`, `FUN_005f5490`, `FUN_005f5500`) : `CActionBank::Choisir`, `PedSetActionTree` ;
  les 68 arbres globaux (`FUN_005f6f20`) ; `PedMePlaying` (`FUN_005f46a0`) ; `lancer_lua --jouer` ; les fondus
  d'`AreaTransitionButes` (0,65 s / 0,5 s) et `TimeCycleButes` lues dans `Globals.cat` (`FUN_0072ad00`) ; le recul des
  portes (`FUN_00416750`, 2,5 m, π) ; `PlayerIsInAreaObject`, `PedLockTarget` ; `tests/test_actionbank`,
  `tests/test_portes`, `tests/test_scriptpeds`.
- `DayCond` (`FUN_006a8b30`, `TimeCycleButes` = 5) et `CurrentMission` / `CurrentClassMission` (`FUN_006aa630`,
  `FUN_006a9ed0`) ; `GetCurrentDay` réel ; `tests/test_missions` ; docs/missions.md.
- `PedIsPlaying` (`FUN_005f3bf0`, `FUN_005f4f80`) : `CActionBank::Joue`, `tests/test_actionbank` ; docs/cat.md.
- Les coups et l'invulnérabilité (`FUN_0047b6b0`, `FUN_004782a0` : +0x138c, +0x1364, +0x1ca8) :
  `CScriptPedPool::Blesser`, `tests/test_scriptpeds` ; `1_02` va jusqu'au combat de Russell.
- La liste de conditions d'un nœud (`FUN_005fb9b0` : NOT, OR, genres 1 et 2) et le champ 44 (rejouable) de
  `MissionData` ; `CMissionBank::Activable`, `tests/test_missions` ; docs/missions.md.
- Les portes `DT_` : le déclencheur de l'objet de porte en cours (+0x394, `FUN_00415160`), le retour gardé de
  neuf zones (`FUN_0042e570`, `FUN_00416750`) ; `CAreaManager::PousserPorte`, `tests/test_portes`,
  `lancer_lua --porte` ; docs/zones.md.
- La durée réelle de la parole : `SpeechDB.bin` (voix, ligne, échantillon) et la table de `Speech.bin` (clé
  `FUN_005a7c10`, banques XACT `SDBK`/`WBND`) ; `CSpeechBank`, `tests/test_speechbank` ; docs/son.md.
- Le préchargement d'une ligne de parole (`SoundPreloadSpeech`, le bloc `DAT_00cfb3b4`, le rappel `FUN_005d49d0`) :
  `CSpeechPreload`, `tests/test_speech` ; la narration de `1_02` passe ; docs/son.md.
- Les conditions des nœuds de mission (`FUN_0061a4f0` construit sur l'enregistrement, à +4) : `MissionCond`
  (mot +2 de l'entrée = réussites, incrémenté par `FUN_006ac910`), `TimeCond` (`FUN_00425cf0`), `ConditionFalse` ;
  `CMissionBank::Evaluer` / `Activable`, `tests/test_missions` ; `1_02` démarre seule après `1_01` ; docs/missions.md.
- Le pavé fermé de `FUN_005c2910` (`FUN_0046d960` en trois dimensions, `FUN_0046d880` en deux) : `PaveContient`,
  derrière `PlayerIsInAreaXYZ`, `PedIsInAreaXYZ` (réelle) et le corona ; `tests/test_zones`.
- `DATInit` lu : `FUN_00416000` refait la table des portes du gestionnaire de zones (listes `SV_` et `DT_`
  appariées au déclencheur du même nom ; `SV_` passe en entrant, `DT_` par son objet), puis `FUN_004154e0`
  crée les objets à ramasser de la zone visible ; `CAreaManager::ReconstruirePortes` / `PasserUnePorte`,
  `tests/test_portes` ; `DATInit` réel dans `lancer_lua` ; docs/zones.md.
- Le corona d'une mission : `FUN_006a8650` lit la piste `MissionButtonTrigger` par ses décalages, le champ 28 est le
  demi-côté du pavé (2 m pour `1_01`, 1 m ailleurs), pas un mode ; `CMissionData` lit demi-côté, marqueur, taille,
  invite ; `tests/test_missions` ; le gestionnaire de `lancer_lua` teste le pavé ; docs/missions.md.
- La parole des scripts : la table des 493 événements de `bully.exe` (0x00ae74e8), la recherche sans la
  casse de `SoundPlayScriptedSpeechEvent`, la réponse de `SoundSpeechPlaying` (locuteur, événement sur
  9 bits, ligne sur 11) ; `src/audio/SpeechEvents`, `tests/test_speech`, réelles dans `lancer_lua` ; docs/son.md.
- L'arbre d'actions global et le chemin d'un nœud (`FUN_005f6c50`, `FUN_005f59b0`, `FUN_004849a0`) :
  `src/core/ActionBank`, `tests/test_actionbank` ; `PedSetActionNode` et `PlayerSetControl` réels dans
  `lancer_lua` ; docs/cat.md.
- `POI`, la cinquième énumération : `FUN_00448e30` lu (groupes du dernier au premier, le nom d'un groupe
  rend son premier point, sinon un point de ce nom), `CDatPools::Poi`, `tests/test_datpools`, réel dans
  `lancer_lua` ; docs/trigger.md.
- Les cinématiques : ce que les scripts appellent (`PlayCutsceneWithLoad` → treize fonctions du moteur), les
  fichiers de `Cuts/Cuts.img` (`.INF`, `.SUB`, piste caméra `.DAT`), `src/cutscene/CutsceneFiles`,
  `tests/test_cutscene` ; docs/cinematiques.md.
- Les zones : `CAreaManager` (table des scripts de zone, zone visible, demande et machine à états de
  `FUN_00416e30`), `tests/test_zones` ; `lancer_lua` charge les scripts de zone avec leur `main`,
  `AreaIsLoading`, `AreaRegisterAreaScript`, `AreaSignalAreaTransitionReadyToLoad`, `CameraFade` réels ;
  `AreaTransitionXYZ` était une version C morte (SGlFunc.lua la définit en Lua) ; docs/zones.md.
- L'octet +0xc de l'entrée de liste de points = l'AREACODE (`FUN_006d59a0`) ; tous les champs d'un
  bloc POINT lus (`CTriggerPointPoint`, `MasqueMeteo` = `FUN_00593f20`) ; docs/trigger.md.

- `MODELENUM` : `src/core/ModelEnum` reconstruit la table des modèles par nom depuis les `.idb` (4 251 noms, sans la casse, -1 sinon, comme `FUN_0051c1e0`) ; `lancer_lua` pose `MODELENUM` et `POI` (celle-ci à -1, pas encore lue) ; `tests/test_modelenum` ; docs/lua.md.

- Les gestes des piétons : `CScriptPedPool::Avancer` joue image par image la marche, la course et le sprint (`PedMoveToPoint`, `PedMoveToXYZ`, `PedStop`), la bagarre (`PedAttack` : poursuite, coups, mort) et `PedMakeAmbient` ; `lancer_lua` journalise arrivées, coups et morts ; `tests/test_scriptpeds` étendu.

- La frontière moteur / scripts : `src/core/LuaApi` lit `docs/api-lua-tables.tsv`, `lancer_lua` ne bouchonne que les 1 508 fonctions du moteur, toute autre globale vaut nil comme dans le jeu ; c'est ce qui bloquait `1_01` (`if gMissionSuccess` vrai sur un bouchon) : **`1_01` se termine réussie à 9,1 s** avec `--entrer _1_01_BULLYTRIG@4 --aller _1_01_ENDPOINT@8 --zone 2@8.1` ; `tests/test_luaapi`.

- Le joueur joué par l'outil : `PlayerIsInTrigger`, `PedIsInTrigger`, `PlayerSetPosPointArea`, `PlayerIsInAreaXYZ`, `AreaGetVisible` réels ; options `--entrer`, `--aller`, `--zone` de `lancer_lua` ; `1_01` passe la bagarre et l'arrivée au bureau (`tools/lur.py` pour lire la condition d'un objectif).

- (7dacc36) Les piétons des scripts : `src/peds/ScriptPedPool` (24 entrées, joueur en 0), `PedCreatePoint` / `PedCreateXYZ` / `PedDelete` / `PedIsValid` / positions / cap / santé réels dans `lancer_lua`, ramassage à la fin de la mission ; `1_01` crée ses trois premiers personnages et attend le joueur dans `_1_01_BULLYTRIG` ; `tests/test_scriptpeds`.

- (549ad27) Les données de mission : `DATLoad(fichier, emplacement)`, `DATUnload`, `DATInit`, les tables `POINTLIST` / `PATH` / `TRIGGER` et `GetPointFromPointList` lus dans le moteur et recréés (`src/core/DatPools`, blocs POINT dans `TriggerFile`, `tests/test_datpools`) ; `1_01` passe à `PedCreatePoint` de vrais handles.

- (ab7fba6) La banque des missions dans `src/core/MissionBank.cpp` (`CMissionBank`, suit les références de `Missions.cat`, `Doors.cat` compris) : 499 entrées, 360 avec un script ; l'écart 360 / 473 venait de `missions.py` (Doors ignoré, pistes perdues), corrigé ; `tests/test_missions`.

- `ForceStartMission` dans `lancer_lua` : table des missions lue dans la banque, machine à états du moteur (`FUN_006ad3e0` : MissionSetup, main, MissionCleanup), `RequestModel` et variantes ; `1_01` va jusqu'à `PedCreatePoint` ; champ 36 de `MissionData` = afficher le titre.

- La banque des missions : `Missions.cat` chargée par `CGame::Initialise` (`FUN_006ac5d0`), forme d'une mission, champs de `MissionData` (24 titre, 28 script, 32 clé de titre, 40 type), `ForceStartMission` comme primitive, `1_01` seule mission du chapitre 1 sans condition ; hypothèse « champ 36 = lancer au début » réfutée (282 missions) ; `docs/missions.md`, `tools/missions.py`.

- Les six encodages des `.agr` (999 à 1004) : déjà décodés depuis le commit e0dc3ee
  (« Les six encodages d'animation »), l'ancien point 1 était resté par erreur.

- Transitions attente / marche, fondus os par os : c2064a9.
- Trajets de `DAT/Trigger.img` et patrouilles : 23746ad, 4c129a1.
- Scènes d'événements à un piéton : bf0ba10.
- Scène à deux `Wall_Hold` (`F_HeldAgainstWall`) : voir le commit « Visite : plaqué au mur ».
- Le format `.lip` (synchronisation labiale) : `src/anim/Lip`, `tests/test_lip`, `docs/lip.md` ; confirmé dans `bully.exe` par l'index et REA (chargeur `FUN_0068df50`, lecture `FUN_0068dd30`).
- Scène à deux `LockerStuff` (`F_LockerStuff`) : la prise debout de StuffGrap, sans le casier ; commit « Visite : fourré au casier ».
- TargetSync : logique du moteur trouvée (`FUN_0060f350`, confirmée par REA) et mesurée contre les flèches : les paires à flèche (prises, bagarres, Wall_Hold, LockerStuff, Swirlie) étaient déjà justes ; les paires sans flèche (sermon, harcèlement, Cuddle) l'appliquent ; le baiser garde son réglage à l'image. Commit « TargetSync : les paires mesurées ».
- Les scènes d'événements à deux piétons, toutes posées (`F_CoupleKissing` n'a aucun point dans Trigger.img). Dernière : `Swirlie` (`F_Swirlie`), qui exécute l'empoignade de LockerStuff, sans l'objet toilettes ; commit « Visite : la tête dans les toilettes ».
- Scène à deux `Tell_Off` (`F_TeacherHarassingKids`) : les boucles 1001 se lisaient déjà ; le vrai blocage était HOLD_IDLE un cran plus bas et le placement (TargetSync 0,9 m, face à face) ; commit « Visite : le sermon ».
- Scène à deux `Cuddle` (`F_CoupleCuddling`), placement côte à côte, et condition IsScriptedAmbient vraie pour les événements scriptés : commit « Visite : bras dessus, bras dessous ».
