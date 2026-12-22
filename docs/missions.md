# Les missions : la banque d'arbres d'actions

La liste des missions n'est pas dans un script Lua : c'est un arbre d'actions,
`Act/Missions.act` (`Missions.cat` dans `Act/Act.img`), le même format que les
comportements des personnages (docs/cat.md). `tools/missions.py` en sort la table.

## Chargement (bully.exe)

- `CGame::Initialise` (0x42ee90, profilé « CGameInitialise ») appelle
  `FUN_006ac5d0("MissionBank", "Act/Missions.act")` juste après l'écran de chargement.
- `FUN_006ac5d0` est une méthode du gestionnaire de missions. Elle charge l'arbre,
  puis `FUN_006ab7e0` le parcourt et range chaque nœud qui porte une piste
  `MissionData` (classe `CMissionData`).
- Champs du gestionnaire relevés dans `FUN_006ac5d0` :

| Champ | Contenu |
|---|---|
| +0x4 | la banque chargée |
| +0x4b8 | tableau des `MissionData`, une entrée de 0x4c octets par mission (la piste copiée) |
| +0x684 | tableau des nœuds de mission (pointeurs) |
| +0x688 | état de chaque mission, 6 octets par mission (le bit 0 de l'octet +4 est lu par `FUN_006aadc0`) |
| +0x744 | nombre de missions |
| +0x754 | nombre de missions de type 0 ou 3, avec l'octet 37 nul et l'octet 74 non nul |
| +0x740 | banque prête |

## La forme d'une mission

`Missions.cat` est la racine : une banque `MissionBank`, une mission factice, et
onze références vers les sous-arbres `chap1` à `chap5`, `classes`, `Minigames`,
`Punish`, `Tutorials`, `Doors` et `Debug`, dans cet ordre. `src/core/MissionBank.cpp`
suit ces références comme `FUN_006ac5d0` ; `tools/missions.py` aussi. Chaque mission
est un nœud jouable :

```
n 1_01                                   ← le nom de la mission (MissionGetName)
   · MissionData 24='1.01 - Welcome To Bullworth Pt 1', 28='chap1\1_01.lua', 32='1_01_TITLE', 40=0 …
  n active                               ← gardé par MissionCanLaunch dans la mission factice
     · MissionButtonTrigger 24='1_01_Corona', 48='BUT_LAUNCH' …
    n RUN
      l Succeed
      l fail
```

Les conditions d'entrée du nœud (`si MissionCond`, `si MissionCond TimeCond`)
disent quand la mission devient lançable (« Les conditions », plus bas).

## Les conditions

Le nœud garde, pour chaque condition, un décalage vers un enregistrement des données.
`FUN_005fa910` passe l'enregistrement à la fabrique `FUN_0061a4f0`, qui cherche le premier
mot (le `HashString` du nom de classe) dans un registre de 419 classes (rempli par
`FUN_0064b090` : nom, création, construction sur place) et appelle la **construction sur
place à +4** : l'objet est bâti sur les données du fichier, sa table virtuelle écrite à +4 de
l'enregistrement. Le champ +k de l'objet est donc le mot +4+k de l'enregistrement.
L'évaluation est l'emplacement 1 de la table virtuelle (`export/rtti.json`).

| Classe (nom du registre) | Construction | Évaluation | Champs |
|---|---|---|---|
| `CMissionCond` (`MissionCond`) | `FUN_0063a170` → `FUN_006a7d50` | `FUN_006a7db0` | +4 le nom haché de la mission, +8 son indice (−2 tant qu'il n'est pas cherché) |
| `CTimeCond` (`TimeCond`) | `FUN_0063a270` | `FUN_006a7380` → `FUN_00425cf0` | +4 heure de début, +8 heure de fin, +0xc minute de début, +0x10 minute de fin |
| `ConditionFalse` (`False`) | `FUN_00638950` | `FUN_006094f0` : rend 0 | — |

- **`MissionCond` est vraie quand la mission nommée a réussi au moins une fois** : l'indice
  est cherché une fois par `FUN_006a9e70` (le premier nœud de ce nom ; −1 rend faux), puis
  `FUN_006aa660` donne l'entrée de 6 octets (+0x688 du gestionnaire) et la condition rend
  `mot +2 ≠ 0`. Ce mot est le **compte des réussites** : `FUN_006ac910`, la fin de mission,
  l'incrémente quand la mission a réussi, et `FUN_006a9ff0` compte les missions où il n'est
  pas nul (+0x748 du gestionnaire). Deux noms sont à part (21.10, sur l'assembleur de `FUN_006a7db0` : « CurrentMission » est
  haché en 0x020c3594, « CurrentClassMission » en 0x020c3590, et l'indice est alors recalculé à chaque
  fois) : **`CurrentMission`** est la mission en cours (`FUN_006aa630` : le second emplacement du
  gestionnaire, +0x5a0, s'il joue, sinon le premier, +0x4bc), **`CurrentClassMission`** la première
  mission de cours active (`FUN_006a9ed0` : bit 0 de l'état posé, type 1).
- **`TimeCond` est vraie quand l'heure du jeu est dans [début, fin[** : `FUN_00425cf0` compte
  en minutes depuis minuit (`DAT_00bceb4b` heures, `DAT_00bceb4a` minutes) et laisse la plage
  passer minuit quand la fin précède le début.

**La liste** : le gestionnaire (`FUN_006ad130`) fait tester au nœud sa liste de conditions
(emplacement +0x4c du nœud), que **`FUN_005fb9b0`** parcourt. Chaque condition a un genre,
l'emplacement 2 de sa table virtuelle : 0 pour une condition (`FUN_00824d30`), 1 pour `ConditionNOT`
(`FUN_006f2ad0`), 2 pour `ConditionOR` (`FUN_00765c70`) ; NOT et OR s'évaluent vrais
(`FUN_00609b30`), ce sont des opérateurs. Le résultat part à vrai ; chaque élément est évalué, et
après un élément de genre 0 le résultat devient sa valeur, après un NOT son contraire, après un OR
la suite est sautée jusqu'au prochain opérateur ; un résultat faux arrête la liste, sauf si
l'élément suivant est un OR, qui est alors sauté. `A B OR C` vaut donc `(A et B) ou C` quand A est
vrai, mais faux dès que A est faux : c'est le moteur. Dans la même boucle, une mission déjà réussie
(mot +2 non nul) n'est réactivée que si l'octet +0x2c de sa `MissionData` (champ 44) est posé : 171
missions sont ainsi rejouables, ni `1_01` ni `1_02`.

La chaîne du chapitre 1, lue dans `chap1.cat` : `1_02` attend `1_01`, `1_02A` attend `1_02`,
`1_02B` attend `1_02B Force Run Dummy`, `1_02C` attend `1_02B`, `1_03` attend `1_02C` et
`1_02B` entre 8 h et 19 h. `CMissionBank::Evaluer` et `Activable` refont les trois classes ;
`tests/test_missions` suit la chaîne et la plage de nuit. Sur les 333 missions jouables qui ont des
conditions, 195 s'évaluent entièrement avec ces trois classes ; les autres attendent
`ConditionGroup` (402 conditions : `ConditionGroupCondition`, `FUN_005fbaf0`, qui évalue un groupe nommé
par la même `FUN_005fb9b0`, la référence n'étant pas encore résolue), et une vingtaine de classes plus rares. **`DayCond`** (`CDayCond`, `FUN_006a7480` → `FUN_006a8b30` sur l'objet
0x020c35e8) compare son champ +4 au jour du calendrier (+0x58 de l'objet, `DAT_020c3640`, ce que
`GetCurrentDay`, 0x5c0c00, rend ; 0 au démarrage, posé entre 0 et 4 par `FUN_0061d320`) ; avec l'octet +8,
le jour est pris modulo le +0x18 de **`TimeCycleButes`** (`DAT_020c88ac`, trouvé par son nom par
`FUN_0072ad00` parmi les pistes « Butes » ; dans `Globals.cat`, position 24 = 5, le diviseur que
`GetCurrentDay(true)` écrit en dur). Les 59 `DayCond` des missions demandent toutes le modulo.

## Les champs de `MissionData`

La position est le décalage dans l'objet de la piste (docs/cat.md, « Les pistes »).

| Position | Sens | Comment on le sait |
|---|---|---|
| 24 | titre de travail | lisible |
| 28 | script Lua de la mission | lisible, `chapN\nom.lua` |
| 32 | clé du titre affiché (`1_01_TITLE`) | lisible, présente dans `Config/Text` |
| 40 | **type** : 0 histoire et courses, 1 cours, 3 boulots et courses de quartier, 4 tutoriels, 5 mini-jeux | répartition sur les 499 entrées ; `FUN_006ac110` traite le type 4 à l'heure, `FUN_006aac70` le type 1 |
| 36 | **afficher le titre au lancement** : pour les types 0, 1 et 3, si l'octet vaut 1 et que la clé du champ 32 n'est pas vide, `FUN_00688050` affiche le titre | `FUN_006ad3e0`, cas 1 et 2 ; d'où les 282 missions à 1 (ce n'est pas « lancer au début de la partie ») |
| 37, 74 | entrent dans le compte +0x754 | `FUN_006ac5d0` |

## Le compte : 499 entrées, 360 lançables

Le tableau +0x4b8 a une entrée **par piste `MissionData`**, et `FUN_006ab7e0` parcourt
tout ce que `Missions.cat` cite, `Doors.cat` compris. `tools/missions.py --types` et
`build/tests/test_missions` tombent sur le même compte :

| Fichier | Entrées | Fichier | Entrées |
|---|---|---|---|
| Missions | 1 (la mission factice) | Minigames | 45 (`ArcadeRace3D` porte deux pistes) |
| chap1 … chap5 | 33, 37, 21, 14, 21 | Punish | 22 |
| classes | 69 | Tutorials | 116, **aucune avec un script** |
| Doors | 17, toutes `none.lua` : des verrous de portes, pas des missions | Debug | 103 |

Par type : 148 d'histoire et courses, 64 cours, 101 boulots et courses, 114 tutoriels,
72 mini-jeux. **360 ont un script** (champ 28 non vide et autre que `none.lua`) : ce
sont celles que `ForceStartMission` peut lancer ; les 139 autres (tutoriels, portes,
cours factices « DO NOT RUN ») n'existent que pour leurs conditions et leurs pistes.

L'ancien écart « 360 côté C++, 473 côté Python » venait de deux défauts de
`missions.py` : il ignorait `Doors.cat` (17) et perdait une piste `MissionData` quand
une autre piste la précédait sous le même nœud (9) ; le C++ ne comptait que les
missions avec script. Les deux lisent maintenant les 499.

## Ce qui lance une mission

- Côté scripts, la primitive est **`ForceStartMission(nom)`**. La bibliothèque de
  test `RunMissionLib` le montre : `RunMission(nom)` attend la fin du chargement
  (`IsStreamingBusy`), puis appelle `ForceStartMission(nom)` ; `Test1_01` fait
  `RunMission("1_01")`. Le jeu l'appelle aussi pour les missions de fin
  d'histoire (`MainMap` pour 5_07, `SGlFunc` pour 6_01 et 3_08).
- Côté banque, une mission devient lançable quand ses conditions sont vraies ; le
  joueur la démarre en entrant dans son marqueur (`MissionButtonTrigger`).
- **Le gestionnaire, à chaque image** (`FUN_006ad130`, objet 0x020c3ca0, lu dans
  `export/fonctions.jsonl`) parcourt les 499 entrées : si les conditions d'entrée du
  nœud sont vraies (aucune condition : toujours), la mission est **activée** (bit 1 de
  l'octet +4 de son entrée de 6 octets en +0x688 ; `FUN_006ab2d0` joue le nœud
  `Active`, donc son `MissionButtonTrigger`, le corona) ; activée, elle **démarre
  seule** (`FUN_006acfa0`) si l'octet +0x33 de `MissionData` (champ 51) est posé et
  qu'aucune mission ne tourne. `SystemAllowMissionManagerToForceRunMissions` (0x5d5110,
  7 octets : `mov byte [0x020c441d], 1`) pose +0x77d du gestionnaire, qui autorise ce
  démarrage pour les missions déjà activées ; `gamemain` l'appelle après ses `DATLoad`.
- **La première mission** : `1_01` est la seule mission de `chap1` sans condition, mais
  son champ 51 vaut 0 (il vaut 1 pour `1_02`, `1_02A`… qui s'enchaînent seules) : elle
  ne démarre pas seule, elle attend le joueur dans son corona. Sa piste
  `MissionButtonTrigger` dit `24='1_01_Corona', 28=2.0, 32=1, 36=0, 40=3, 48='BUT_LAUNCH'`
  là où presque toutes les autres disent `28=1.0, 32=1, 36=1, 40=25`. **Les positions des
  attributs sont les décalages dans l'objet** que `FUN_006a8650`, la mise à jour de la
  piste, lit à chaque image (18.10.2026) : +0x1c (champ 28) est **le demi-côté du pavé**
  où le joueur doit être, testé par `FUN_005c2910(1, 0, 3, x, y, z, r, r, r, …)`, le même
  pavé fermé que `PlayerIsInAreaXYZ` : 2 m pour `1_01` (19 coronas sur 212), 1 m
  ailleurs ; +0x20 (32) le type du marqueur, +0x24 (36) l'octet qui autorise sa taille
  +0x28 (40, un entier : 25, 23, et 3 pour `1_01`) ; +0x30 (48) la clé de texte de
  l'invite (`BUT_LAUNCH`, `BUT_MISSION` pour la mission factice), affichée par
  `FUN_0068f420` une fois dans le pavé ; +0x44 la position du point, +0x50 son lacet.
  Dans le pavé, et si la mission est lançable (`FUN_006aa840`) et le joueur libre
  (`FUN_0050de00`, `FUN_00473e80`, `FUN_004ce540`, deux `FUN_004d32a0` : non lus), le
  moteur lit la manette (`FUN_007386f0(10, 0)`, `FUN_007387b0(9, 0)`) et appelle
  **`FUN_006acfa0(mission, 0)`**, le joueur passant à
  `/Global/SimpleLoco/Mission/InvulnerableIdle`. Ce n'était donc pas un « mode » :
  `28` est une longueur. `1_01_Corona` est une liste de points de `MisTrig.dat` (que
  `gamemain` charge, `DATLoad("MisTrig.DAT", 1)`), en (297.3, −71.5, 4.9), à 24,8 m de la
  grille où `gamemain` pose le joueur à la nouvelle partie (`SystemShouldMovePlayer` →
  `PlayerSetPosXYZArea(272.68, −73.13, 6.97, 0)`) : le joueur sort du bus, marche jusqu'au
  marqueur, et `1_01` commence (son `MissionSetup` le ramène à la grille et joue la
  cinématique `1-1-1`). `tests/test_missions` vérifie les champs (conditions, champ 51,
  corona, demi-côté, marqueur, taille, invite) ; 27 missions jouables n'ont aucune
  condition (1_01, 25 mini-jeux, 1 punition).
- `SMissPass.F_LaunchingMission` prépare l'état du monde selon la mission lancée
  (`MissionGetIndex`, `1_01`, `1_02A`…) : à lire quand on branchera le lancement.
- **Dans `lancer_lua`**, `--nouvelle-partie` rejoue tout cela sans `--mission` :
  `SystemShouldMovePlayer`, `PlayerSetPosXYZArea`, `AreaTransitionXYZ`,
  `SystemAllowMissionManagerToForceRunMissions`, `IsMissionCompleated` (les réussites
  de la partie), `MissionGetIndex` sont réels, et le gestionnaire réduit active les
  missions sans condition et lance celle dont le joueur est dans le pavé du corona
  (demi-côté du champ 28 ; l'invite et la manette ne sont pas jouées). Avec `--aller 1_01_Corona@3`, le joueur marche au
  marqueur : **`1_01` démarre à 3,0 s par le gestionnaire, et se termine réussie à 13,5 s**, puis **`1_02` s'active et démarre seule**
  (`--sans-cinematiques --entrer _1_01_BULLYTRIG@7 --zone 2@9 --aller _1_01_ENDPOINT@11`) ; `MainMap.lua` est
  chargé à 0,17 s par la première demande de zone de `gamemain`. Les conditions sont
  évaluées par `CMissionBank::Activable` (« Les conditions ») ; une mission qui en porte une
  d'une classe pas encore lue reste inactive, et une mission réussie n'est plus reprise par l'outil.

## Le déroulement d'une mission (bully.exe)

La machine à états du gestionnaire est `FUN_006ad3e0`, appelée à chaque image :

1. `FUN_006acba0` : l'objet script de la mission est créé à partir du champ 28
   (`FUN_005dbf90`, le CreateNameSpace des scripts), le thread `MissionSetup` est
   lancé (`FUN_005d9d20`) et tourne jusqu'à cinq images de suite, tant que
   `FUN_005d8db0("MissionSetup")` répond qu'il n'est pas fini (état du thread ≠ 4).
2. Cas 2 : `MissionSetup` fini, `FUN_006abf20` lance le thread `main` sur le même
   objet script.
3. Cas 9 : `main` fini, `FUN_006abed0` lance `MissionCleanup` et pose le drapeau
   de fin de l'objet script (+0x1150).
4. Cas 10 : `MissionCleanup` fini, la mission est terminée.

## Dans lancer_lua

`build/outils/lancer_lua 60 --mission 1_01` charge la banque par `CMissionBank`
(499 entrées, 360 avec un script), lance `main.lua` puis, à 1 s,
`ForceStartMission("1_01")`, et suit la machine à états ci-dessus. Une mission sans
script est refusée avec son nom.
`MissionSucceed` et `MissionFail` arrêtent `main` ; `MissionActive`,
`MissionActiveSpecific`, `MissionGetCurrentName` répondent pour de vrai.
`RequestModel`, `WeaponRequestModel` et `VehicleRequestModel` renvoient « chargé »
(le moteur renvoie vrai quand l'état de diffusion vaut 1 ; l'outil n'a pas de
diffusion). `DATLoad("1_01.DAT", 2)` et les tables `POINTLIST`, `PATH`, `TRIGGER`
sont réels (docs/trigger.md) : `PedCreatePoint(85, 534, 2)` reçoit maintenant le
handle de `_1_01_CHEERPOINTS` et non plus un bouchon. Les globales qui ne sont pas des
fonctions du moteur valent nil (voir plus bas, « Ce qui la bloquait »).

Les piétons des scripts sont un pool de 24 (`src/peds/ScriptPedPool`, le joueur en 0
comme `PlayerGetPedIndex` le dit, `tests/test_scriptpeds`) : `PedCreatePoint`,
`PedCreateXYZ`, `PedDelete`, `PedIsValid`, `PedIsPlayer`, `PedGetPosXYZ`, `PedSetPosXYZ`,
`PedGetHeading`, `PedFaceXYZ`, `PedIsDead`, `PedGetHealth`, `PedSetHealth`,
`PlayerGetHealth` répondent dessus ; un piéton qu'une mission laisse derrière elle est
libéré à la fin de la mission (le moteur le note à l'objet script, `FUN_005d94d0`).

Un coup passe par `FUN_0047b6b0` puis `FUN_004782a0` (`CScriptPedPool::Blesser`) : rien si la cible
a le drapeau 12 (+0x1344) ou est invulnérable (le drapeau 30, +0x138c : `PedSetInvulnerable`, 0x5c9160, et
`PlayerSetInvulnerable`, 0x5d1810, pour le joueur), ou si l'attaquant est le joueur (type 13) et la cible
invulnérable au joueur (le drapeau 20, +0x1364, `PedSetInvulnerableToPlayer`, 0x5c9200) ; sinon la santé (+0x1cb8) baisse sans passer sous 0 ni sous
la santé minimale (+0x1ca8, `PedSetMinHealth`, 0x5c8ef0). Dans `1_02`, le bully de l'entraînement (`GN_Bully05`) frappe
le joueur rendu invulnérable, et le joueur garde ses 150 points de vie.

Les piétons ont un geste à la fois, joué image par image (`CScriptPedPool::Avancer`) :
`PedMoveToPoint(ped, allure, liste, n)` et `PedMoveToXYZ(ped, allure, x, y, z)` font
marcher (allure 0 et 1), courir (2) ou sprinter (3 : les deux élèves de `_1_01_KIDRUN`)
vers un point, à 1,4 / 2 / 3,5 / 5 m/s (ordres de grandeur, à mesurer sur le jeu) ;
`PedStop` arrête ; `PedAttack(attaquant, cible, style)` lance une poursuite à la course
puis un coup de 10 points de vie toutes les 0,8 s à 1,2 m, jusqu'à la mort de la
cible (`PedIsDead`), le style n'étant pas joué ; `PedSetHealth(ped, 0)` tue ;
`PedMakeAmbient` rend le piéton à la population (il n'est plus ramassé avec sa
mission). Les arrivées, les coups et les morts passent au journal. Sur `1_01`, les
trois premiers personnages, rendus ambiants, marchent vers `_1_01_CHEERPOINTS` et y
arrivent entre 10 et 14 s ; l'élève qui sprinte vers le point 3 de `_1_01_KIDRUN`
n'y est pas encore quand la mission se termine, et son poursuivant (3,5 m/s contre
5) ne l'a pas rattrapé.

Résultat pour `1_01` : `MissionSetup` (chargement de l'arbre `Act/Conv/1_01.act`,
`DATLoad("1_01.DAT", 2)`, joueur placé, transition de zone) fini en 0,2 s ; `main`
coupe le contrôle du joueur, règle la météo, charge sept groupes d'animations et 17
modèles, règle les personnages uniques, la réputation des six factions, place le
joueur, vide la zone, crée les trois premiers personnages (`PedCreatePoint(85, …)`,
`99`, `145` sur `_1_01_CHEERPOINTS` et `_1_01_SECSPAWN`), les tourne vers le joueur,
leur pose `/Global/1_01/Talking`, rend le contrôle, pose le marqueur et l'objectif
`1_01_StandGround`, puis **attend que le joueur entre dans `_1_01_BULLYTRIG`**
(`PlayerIsInTrigger(483)` à chaque image). C'est le jeu qui attend le joueur, plus un
bouchon qui échoue.

**Jouer le joueur depuis l'outil.** `PlayerIsInTrigger`, `PedIsInTrigger` (la zone du
déclencheur, `CTriggerZone::Contient`), `PlayerSetPosPointArea`, `PlayerIsInAreaXYZ`
(un pavé de demi-côté « rayon », `FUN_005c2910`) et `AreaGetVisible` (`DAT_00bd1008`,
la zone où est le joueur) sont réels. Trois options font faire au joueur ce que le
moteur attend de la manette : `--entrer DECLENCHEUR@s` le pose dans un déclencheur,
`--aller LISTE[,n]@s` (ou `x,y,z@s`) à un point, `--zone N@s` lui fait passer une porte.
`1_01` lu avec `tools/lur.py` (fonction `CheckObjs`, ligne 684) :

    build/outils/lancer_lua 14 --mission 1_01 --sans-cinematiques --entrer _1_01_BULLYTRIG@4 --zone 2@6 --aller _1_01_ENDPOINT@8

(sans `--sans-cinematiques`, la cinématique `1-1-1` se joue pour de vrai pendant `MissionSetup`,
61,7 s, et tout se décale d'autant : docs/cinematiques.md.)

1. Objectif `1_01_StandGround` ; le joueur entre dans `_1_01_BULLYTRIG` → le premier
   élève redevient ambiant, un bully (modèle 69) est créé sur `_1_01_FIGHTBULLIES` et
   `PedAttack(5, 4, 3)` lance la bagarre (que l'outil ne joue pas).
2. `AreaGetVisible() == 2` (l'intérieur de l'école ; le `PlayerIsInAreaXYZ` sur
   `_1_01_ENDPOINT` qui précède est calculé mais n'entre pas dans le test compilé ; l'AREACODE
   5 du point est un reste de l'ancien intérieur du bureau, docs/zones.md) → la secrétaire
   (59) est créée sur `_1_01_SECRETARYINOFFICE`, la population revient. La zone change par
   une porte (`--zone 2@6`) : 14 images, un fondu, `MainMap.lua` retiré, `SchoolHallways.lua`
   chargé, et la zone visible passe à 2 à 7,66 s (`src/core/AreaManager`).
3. Puis deux élèves (69 et 102) sur `_1_01_KIDRUN`, `PedMoveToPoint`, `PedAttack`, et
   le joueur attendu dans `_1_01_CHECKOBJS1` (les deux élèves redeviennent ambiants).
4. Le joueur dans `_1_01_PRINCOFFICE` (le point 1 de `_1_01_ENDPOINT` est déjà dedans)
   et `gMissionSuccess` pas encore posé → contrôle coupé, `/Global/1_01/WaveToSec`,
   `SoundPlayScriptedSpeechEvent(M_1_01, 101)`, attente de `SoundSpeechPlaying`, puis
   `gMissionSuccess = true`, `gMissionRunning = false` : la boucle de `main` s'arrête,
   `L_StopMonitoringTriggers`, `L_CutsceneFade`, **`MissionSucceed(true, false, false)`**.

**`1_01` se termine, réussie, à 10,5 s** (0,80 s de parole de Jimmy à la secrétaire, docs/son.md) :
`main fini, MissionCleanup`, le nettoyage
rend les modèles uniques, décharge les animations, rend le contrôle, et les cinq
piétons laissés par la mission sont libérés.

Ce qui la bloquait n'était pas une fonction du moteur mais une globale de script :
`lancer_lua` répondait à toute globale inconnue par un bouchon (une table, donc
vraie), et `if gMissionSuccess then` était vrai avant même que la mission ne pose la
variable. Dans le jeu, `_G` ne contient que les 1 508 fonctions de `CreateLuaState`
et ce que `util.lua` pose ; tout autre nom vaut nil. `src/core/LuaApi` lit
`docs/api-lua-tables.tsv` et `IndexGlobal` ne bouchonne plus que ces noms-là
(`tests/test_luaapi`). Sur cette partie, trois globales de script sont lues avant
d'être posées, et valent nil comme il faut : `gMissionSuccess`, `misObj`, `F_StoreSweep`.

**La grille du magasin** (07.11, séance 2) : `main` crée la grille fermée du magasin de l'école (`CreatePersistentEntity
("SCStoreGte_Closed", -611.652, -313.9, 2.00164)`, le CObject persistant 32) et la fait suivre son trajet (`PAnimFollowPath(8194,
0, 66, false)`, puis `PAnimSetPathFollowSpeed(8194, 0, -1.2)`), comme `1_02` (le CObject 3, le trajet 28) et `1_05` (le trajet 67).
La grille fermée du magasin (`SCStoreGte_Closed`) est posée au départ de son trajet dans `1_01`, `1_02` et `1_05`, et sa vitesse de -1,2 ne la fait pas bouger.

## `1_02` après `1_02_FightMsg` (23.10.2026)

Lu dans `1_02.lur` (`tools/lur.py`) : quand la leçon des coups au sol réussit, `F_MonitorTraining1` (stade 7) affiche
`1_02_FightMsg`, pose la santé minimale du bully (`GN_Bully05`, modèle 146) à 5 (`PedSetMinHealth`), sa colonne 8 à
100 (`GameSetPedStat`), `bCreateCrowd`, et passe la main à `F_MonitorTraining2`. Jusque-là, `T_MonitorBullyHealth`
remontait sa santé à la moitié de sa santé de départ quand elle passait dessous. `F_MonitorTraining2` attend que
`PedGetHealth(bully) == 5` : objectif `1_02_HumiliateHim`, `TutorialStart("HUMILIATEX")` ; puis que le joueur joue une
humiliation (`…/Humiliate_Me/5-8_IndianBurn`, `5-8_HitSelf`, `5-8_NoogieSpit` ou `…/WaitForVictim/EmergencyAnim`) :
`PlayerSetControl(0)`, santé minimale à -1 ; il attend la fin de l'humiliation, une santé nulle, que le bully joue
`/Global/HitTree/KnockOuts`, fond au noir et appelle `F_SetupRussellFight`, qui joue la cinématique (`F_DoCutscene`)
et pose l'état `passed`. `F_HealthTutorial` répond 0 ou 1 selon `bBullyNISLaunched`.

Avec l'outil (docs/cat.md, « Les dégâts, la santé et l'humiliation ») :

    G=/Global/Actions/Grapples/Front/Grapples
    build/outils/lancer_lua 95 --mission 1_02 --sans-cinematiques --porte DT_ischool_FrontDoorL@3 --entrer _GARYTRIGGER@6 \
      --jouer /Global/HitTree/Standing/BlockHits@42 --jouer /Global/GlobalLoco/Locomotion/Combat/0_BLOCK_0:Act/Globals/GlobalLoco.act@45 \
      --demander 0@46 --sequence @48 --sequence @51 --sequence @53 --jouer $G/GrappleAttempt/GrappleSuccess/GIVE@54 \
      --sequence @56 --jouer $G/GrappleMoves/GrappleStrikes/HitC/Charge@57 --jouer $G/GrappleAttempt/GrappleSuccess/GIVE@60 \
      --sequence @62 --sequence @63 --jouer $G/GrappleMoves/DirectionalPush/PushFwd@64 --sequence @66 \
      --jouer /Global/TrainingPlayer/Attacks/GroundAttacks/GroundAttacks/Strikes/HeavyAttacks@67 \
      --jouer /Global/TrainingPlayer/Attacks/Strikes/LightAttacks@72,73,74,75,76,77,78,79,80,81,82 \
      --jouer /Global/Player/Social_Actions/HarassMoves/Humiliations/Humiliate_Init:Act/Player.act@84

(`LANCER_JOURNAL=300000` pour voir les objectifs : le journal s'arrête à 400 lignes.) Le coup de pied au sol de 67 s
ôte 8 points (95 → 87) et `1_02_FightMsg` s'affiche à 67,2 s ; le bully se relève (`BellyUpGetUp`, 67,9 s) et revient
à `Fight_Tutorial` ; chaque jab (`JAB`, 8 points) le fait réagir debout (`Standing/Melee`, qui exécute `Base/HitBase` :
sa `DamageHandle` porte les dégâts) ; au onzième, il est à 5 points : **`1_02_HumiliateHim` à 82,1 s**,
`TutorialStart("HUMILIATEX")` à 83,2 s.

Le soir du 23.10 (docs/cat.md, « L'humiliation »), la même commande, avec 125 secondes au lieu de 95, mène `1_02` au
bout : au septième jab (76,16 s, 47 points sur 95, sous la moitié), le bully reçoit le groupe d'humiliation 0
(`HUMIL_5-8_A`, tiré pour un Medium). À 84 s, l'humiliation commence : le joueur joue `WaitForVictim` et rejoint sa
victime (`SeekEntityPosition`), le bully descend dans `Humiliate_Me/5-8_NoogieSpit/Success/Load`, demande le groupe
d'animations et retient sa ligne (`HUMILIATION_ANIM` 3). À 84,08 s, les conditions de `RCV` passent (groupe chargé,
ligne prête, le joueur à 0,97 m devant lui) : le bully joue `RCV` et fait jouer `GV` au joueur, que le script attend
(`…/Humiliate_Me/5-8_NoogieSpit`) ; sa ligne part à 84,41 s. `GV/END` (89,30 s) le renvoie dans `RCV/END`, qui exécute
`HumiliateFlee` : 500 points ôtés, il en avait 5 ; il joue `HitTree/KnockOuts` à 93,56 s, l'écran passe au noir et
`F_SetupRussellFight` joue la rencontre avec Russell (`EnterNIS` à 96,13 s, `MeetRussell`, `ExitNIS` à 119,10 s) puis
**`MissionSucceed` : `1_02` se termine réussie à 119,13 s**.

    build/outils/lancer_lua 125 --mission 1_02 … (les mêmes options)

Sans les conditions de `RCV`, le joueur passe en `WaitForVictim/EmergencyAnim` au bout de 5 s (89,03 s) et le script
l'accepte aussi : `1_02` réussit alors à 117,38 s.

La nuit du 23.10 (docs/cat.md, « Les arbres de l'IA »), la même commande joue l'arbre de l'IA du bully à la place du
geste `PedAttack` : `PedSetAITree(1, "/Global/AI_FightTutorial", …)` et `PedAttack(1, 0, 3)` (un objectif d'attaque)
le font entrer dans `Combat/…/CombatLoco` à 30,06 s ; il se tient à 1,5 m du joueur (la zone de combat 0), son
`CombatActions` boucle (`ControlNode`, `PostHit/OnGround`, `PostHit/Hit` ; `Offense` attend `F_CanBullyAttack`), et c'est
la mise à jour de `ManageTargets` qui lui donne le groupe 0 à 76,20 s, au septième jab. À 89,40 s, `GV/END`, qu'aucune
piste ne retient, rend la main à l'arbre du joueur ; le bully joue `RCV/END`, perd son objectif d'attaque, reçoit un
`FleeObjective` (`HumiliateFlee`), se retourne et tombe en avant (`KnockOuts/Rear/Rear`, 93,65 s) sans toucher le joueur
resté dans son dos ; la rencontre avec Russell suit et **`MissionSucceed` : `1_02` se termine réussie à 119,03 s**.

    build/outils/lancer_lua 125 --mission 1_02 … (les mêmes options ; LANCER_IA=1 pour les contrôleurs des spawn)

Limites : le bully ne court pas pendant `RunStart` (la piste `Locomotion` exécute une intention de mouvement que rien ne
pose dans `AI_FightTutorial` pour l'objectif 22) ; l'intention `Short` de `CombatActions` ne fait pas jouer
`Offense/Short` à son arbre d'actions (les passages viennent des `ActionOpps` des références montées, la pile du
contexte) ; un coup ne touche qu'une cible devant l'attaquant (supposé, faute des sphères des os).

Le 26.10 (docs/cat.md, « Les références montées ») : `LuaCond` appelait la fonction dans `_G`, où les noms d'une mission
n'existent pas (`CreateNameSpace`) : `F_CanBullyAttack` et `F_CanBlock` valaient toujours nil, donc 0. Appelée par `NSCall` dans
l'espace de noms de `1_02.lua`, comme `FUN_005d8000`, `F_CanBullyAttack` rend 1 pendant la leçon de parade : de 31,12 s à
42,60 s, l'intention `Short` de `CombatActions` fait passer l'`Opportunity` `../../../Offense` des `ActionOpps` de
`Locomotion.act` (montées sous `Fight_Tutorial/Default_KEY`) et le bully enchaîne `Offense/Short/Strikes` : le moulinet
(`WINDMILL_R`, puis `Windmill_L`, puis le coup lourd `WINDMILL_HEAVY_R`), dont les coups portent sur le joueur (invulnérable,
il réagit dans `HitTree/Standing`) ; la leçon passe ensuite à la prise (`F_CanBullyAttack` à 0). `1_02` reste réussie à
119,03 s.

Le 27.10 (docs/cat.md, « Les conditions lues le 27.10.2026 ») : la même commande ; les conditions du HUD, des manettes, des
armes, du social, des caméras, `CollisionStart`, `AttackPhase`, `AttackTimer`, `Attacked`, `FightClass`, `RangeToFocus` se
décident. Ce qui change dans la partie : le joueur passe par `GrappleOpps` après chaque `GIVE` (54,19 et 60,19 s, `Controller`
lu), par `Combat/CombatTransition/CombatIdle_Out` après la parade (45,01 s, `AttackTimer`), et le bully qui gagne sa zone joue
`Locomotion/Free/Sprint` au lieu de `RUN` (30,10 s : la vitesse 1,5 du pas de `CombatLoco`). `CameraGetActive` rend 1 et l'écran
est large de 22,80 à 29,40 s. `1_02` reste réussie à 119,03 s, `1_01` à 10,46 s ; au bilan de fin ne restent que `WeaponNeedInit`
(762), `MissionCond` (28), `ConversationActive` (19), `PedIsInOutfit` (17), `OnMission`, `PropTargetInteractive` et
`ParametricTime`.

Le 27.10 au soir (docs/cat.md, « La vitesse de l'intention, lue le 27.10.2026 (soir) ») : l'approche de `CombatLoco` s'arrête au
petit rayon (0,9 m, `FUN_0062c740`), plus au grand ; le bully se tient plus près du joueur, qui le rejoint plus tôt pour
l'humiliation (`GV` à 84,12 s, `RCV/END` à 89,33 s) : **`1_02` se termine réussie à 118,93 s**. Pendant `RunStart`, le joueur est sous
le petit rayon : la vitesse de l'intention est 0 dans le jeu aussi, le bully tombe sur place. `MissionCond` et `OnMission` sont jugées dans les arbres
d'actions : la charge de la prise (57 s) se lâche d'elle-même (`Charge/Release`, 57,09 s), le cours de lutte `C_Wrestling_1` n'étant
pas réussi. Avec `AttackerConditionGroup` et la fin demandée par une `Opportunity` sans nœud (docs/cat.md), le bully pare quatre
jabs (73,16, 82,14, 84,15, 86,16 s) ; la commande devient :

    build/outils/lancer_lua 130 --mission 1_02 … (les mêmes options, sauf :)
      --jouer /Global/TrainingPlayer/Attacks/Strikes/LightAttacks@72,73,74,75,76,77,78,79,80,81,82,83,84,85,86 \
      --jouer /Global/Player/Social_Actions/HarassMoves/Humiliations/Humiliate_Init:Act/Player.act@87

et **`1_02` se termine réussie à 121,94 s** (`1_02_HumiliateHim` après le jab de 85,14 s, 7 → 5 points).

Le 03.11 (la condition `stat` et son tirage, 0x5ffff0 : la colonne de pedstats.dat devient une chance en pour cent), le bully pare
selon sa colonne de parade : six ou sept jabs sur quinze. La commande allonge la série et repousse l'humiliation :

    build/outils/lancer_lua 140 --mission 1_02 … (les mêmes options, sauf :)
      --jouer /Global/TrainingPlayer/Attacks/Strikes/LightAttacks@72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89 \
      --jouer /Global/Player/Social_Actions/HarassMoves/Humiliations/Humiliate_Init:Act/Player.act@90

Le bully tombe à 5 points à 89,13 s (`1_02_HumiliateHim`), `RCV/END` à 95,37 s, `KnockOuts/Rear/Rear` à 99,40 s, puis la rencontre
avec Russell : **`1_02` se termine réussie à 124,97 s**.

**Le vrai chemin (05.11.2026).** Jusque-là, la cinématique des bullies (la fonction 35 de `1_02.lur`, lancée à 22,27 s) venait d'un
bouchon : `T_MonitorBullies` (la fonction 64, créée par `F_SetupBoysDormBullies` à 6,01 s) lance `F_FireBullyNIS` quand
`PedGetWhoHitMeLast` d'un des trois bullies rend le joueur, et le bouchon rendait 0, la poignée du joueur. Réelle (0x5c8c60), elle ne
rend rien tant que personne ne les a frappés. La fonction 8 lance aussi la cinématique quand le joueur est dans `_1_02_RUSSELTEASE` :
la commande y entre à 22,3 s. La cinématique part à 22,31 s, une image plus tard, et le combat tire ses parades autrement ; la série de
jabs va jusqu'à 96 s et l'humiliation part à 98 s :

    build/outils/lancer_lua 160 --mission 1_02 --sans-cinematiques --porte DT_ischool_FrontDoorL@3 --entrer _GARYTRIGGER@6 \
      --entrer _1_02_RUSSELTEASE@22.3 … (les options de la parade, de la prise et du coup au sol, comme plus haut) \
      --jouer /Global/TrainingPlayer/Attacks/Strikes/LightAttacks@72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96 \
      --jouer /Global/Player/Social_Actions/HarassMoves/Humiliations/Humiliate_Init:Act/Player.act@98

Le bully tombe à 5 points à 93,16 s (`1_02_HumiliateHim`), `RCV/END` à 103,32 s, `KnockOuts/Rear/Rear` à 107,55 s : **`1_02` se termine
réussie à 132,92 s**.

**Les jabs par `--frapper` (06.12.2026).** `--frapper` prend le coup léger de l'arbre que porte le joueur (`/Global/TrainingPlayer`
quand `PedSetActionTree` le lui a posé) et cesse quand le piéton est à sa santé minimale (`PedSetMinHealth`, 5 depuis 67,16 s). La
série fixe d'un jab par seconde devient `--frapper 1@72-98` ; l'humiliation part à 80 s, la première seconde entière après
`TutorialStart("HUMILIATEX")` (79,76 s, que le script lance quand le bully est à 5 points) :

    build/outils/lancer_lua 160 --mission 1_02 … (comme plus haut, sans la série de jabs) --frapper 1@72-98 \
      --jouer /Global/Player/Social_Actions/HarassMoves/Humiliations/Humiliate_Init:Act/Player.act@80

Douze jabs, tous portés (de 72,14 à 78,74 s, 95 → 5 points ; `1_02_HumiliateHim` à 78,74 s), `5-8_NoogieSpit/RCV/END` à 85,34 s :
**`1_02` se termine réussie à 114,94 s**.

## `1_03` (27.10.2026, nuit)

`1_03` (« The Setup ») s'enchaîne après `1_02C` et `1_02B`, entre 8 h et 19 h (« Les conditions »). Lancée seule
(`build/outils/lancer_lua 60 --mission 1_03 --sans-cinematiques`), son `MissionSetup` se joue jusqu'au bout (1,25 s : la cinématique
`1-03` chargée puis sautée, `1_03.DAT`, douze groupes d'animations, quatre arbres, la population vidée) ; `main` crée les bullies,
Davis (modèle 99, `1_03_Davis.act`, invulnérable, sprint infini) et Peter, puis lance la poursuite d'introduction :
`PedFollowPath(Davis, PATH._1_03_SCHOOLFLEE, 0, 3, cbSchoolFlee)` et `PedFollowPath(joueur, PATH._1_03_PURSUE, 0, 2,
cbIntroPursueDone)`, et attend `bIntroPursueDone`, que pose le rappel quand le joueur atteint le dernier nœud de son trajet
(`node == PathGetLastNode(path)`, lu dans `1_03.lur`). L'outil s'y arrêtait ; depuis la piste `FollowPath`, la poursuite démarre.

Ce qui est lu du suivi d'un trajet (le code est dans `src/peds/ScriptPedPool` et `lancer_lua`) :

- **`PedFollowPath`** (0x5cfbf0, réel dans `lancer_lua`) : un `FollowPathObjective` (type 12, `FUN_0046fc20`) ; le trajet +0x10, le
  départ +0x14 (sixième argument), le mode +0x24 (troisième), la vitesse +0x3c (l'allure du quatrième, `FUN_005c6180`), trois rappels
  Lua (+0x2c, cinquième ; +0x30, septième ; +0x34, huitième). Un objectif neuf arrête le contrôleur de l'IA et vide la file.
  **`PathGetLastNode`** (0x5bc600) : le nombre de nœuds moins 1, nil sans trajet.
- **La piste `FollowPath`** (0x93800c) : son lancement (`FUN_0062c290`) recopie l'objectif (`FUN_0062c1e0`) ; sa mise à jour
  (`FUN_0062eb70`) attend la fin de l'attente d'un nœud (+0x1c), puis compare la distance à plat au nœud visé au rayon du piéton
  (+0x51c, `PedPathNodeReachedDistance` 0x5cd930) ; atteint, le rappel +0x2c est appelé avec (piéton, trajet, nœud)
  (`FUN_0062e640`), puis les actions du nœud (`FUN_0062e780`), son attente, ou le nœud suivant (`FUN_0062e5f0` → `FUN_0061acc0`) ;
  sinon le pas (`FUN_0062ee20` : le but lissé `FUN_00621a30`, la navigation `FUN_004a4eb0`). Entre deux nœuds sans arrêt, le passage
  se voit au **plan** du nœud (`FUN_0061afa0` le pose : la direction vers la suite, ou dans un virage la perpendiculaire à la
  bissectrice ; `FUN_0062eaa0` le teste à chaque image et appelle les deux rappels, +0x2c puis +0x30). Les nœuds d'arrêt
  (`FUN_0061ad60`) : des actions, une attente, le dernier nœud des modes 0 et 3, les bouts de l'aller-retour. Le nœud suivant
  (`FUN_0061acc0`) : une fois (0), en boucle (1), aller-retour (2, le sens +0x34), sur place (3). La fin retire l'objectif
  (`FUN_00621c80`). `ScriptPedSuiviSuivant`, `ScriptPedSuiviArret`, `ScriptPedSuiviPoserPlan`, `ScriptPedSuiviPlanPasse`,
  `tests/test_scriptpeds`.
- **L'arrivée à un nœud** (`FUN_0062eb70`, lu à l'assembleur de 0x62ec10 à 0x62edd3) : la distance à plat sous le rayon (+0x51c),
  multiplié par 3 à vélo sauf au dernier nœud d'un trajet suivi une fois ; une attente positive (+0x1c du nœud) fait attendre la piste
  jusqu'à maintenant + attente × 1000 ms (`_DAT_0090d3d8` = -1000, soustrait) et tourner le piéton vers le lacet du nœud moins 90
  degrés (`FUN_0062c300`, plus 180 à vélo). `PedPathNodeReachedDistance` est réelle (`ScriptPedSuiviAtteint`, `ScriptPedSuiviEcheance`,
  `ScriptPedSuiviCap`). Dix scripts seulement l'appellent, contre 105 qui suivent un trajet.
- **Le rayon par défaut** : 1 m. Il n'est écrit ni par le constructeur de `CPed` (`FUN_0047ffe0`) ni par celui du composant de visée
  (`FUN_0048c1b0`), dont +0x51c est le +0x160, mais par sa remise (`FUN_0048c430`, `fld1` en 0x48c5c9 puis 0x48c5d1), que la remise
  du piéton (`FUN_00474f50`, 0x474f71) appelle depuis le constructeur.
- **La piste jouée par l'outil** (`AvancerSuivis`, comme un geste : le moteur la lance depuis l'arbre de l'IA,
  `GeneralObjectives/FollowPath`) : le lancement depuis l'objectif, l'attente, l'arrivée sous le rayon avec les plans en attente
  (`FUN_0062e640`), le but lissé à 3 × la vitesse de l'intention + 3 m devant la projection sur le segment (`FUN_00621a30` →
  `FUN_005e7560`, qui fait avancer le nœud visé quand le but dépasse un nœud sans arrêt), le passage des plans (`FUN_0062eaa0`),
  la fin qui retire l'objectif ; l'arrêt rend son état à l'objectif (`FUN_0062c230`). Le pas va droit vers le but, à la vitesse de
  l'allure de l'outil ; les actions des nœuds (`FUN_0062e780`) ne sont pas suivies. `DistanceBetweenCoords3d` (0x5bfac0) et
  `DistanceBetweenCoords2d` (0x5bfc10) sont réelles.
- **Dans `1_03`** : le joueur suit `_1_03_PURSUE` (deux nœuds, 2,28 et 3,37 s), le rappel pose `bIntroPursueDone`, le script rend la
  main (`PlayerSetControl(1)`, `TutorialStart("SPRINT1")`, l'objectif `1_03_INSTRUC02` à 3,40 s) ; Davis file sur `_1_03_SCHOOLFLEE`
  au sprint (nœuds 0 à 5 de 2,31 à 7,99 s). Le joueur de l'outil ne le poursuit pas : `1_03_D13` (8,81 s, il s'éloigne), puis
  `MissionFail("1_03_D11")` à 28,81 s. La suite est de jouer la poursuite (`--aller` sur le trajet de Davis). Dans `1_02`, le piéton 2
  suit le trajet 21 depuis 2,11 s, jusqu'à ce que le script le supprime (22,04 s) : rien d'autre ne change.

**La poursuite jouée (02.11.2026).** `--suivre PIETON[,d]@s` joue la manette du joueur : à partir de s secondes, il court au sprint
sur la trace du piéton (ses positions, une tous les 0,5 m) tant qu'il en est à plus de d mètres, sauf quand le script a repris le
contrôle (`PlayerSetControl(0)`) ou que le joueur suit lui-même un trajet. Lu dans `1_03.lur` : `ChaseOneLoop` échoue par
`F_CheckDistanceFailure` (`PlayerTooFarFromDavis` : plus de 35 m, `DistanceBetweenPeds3D` de la bibliothèque Lua sur `PedGetPosXYZ` ;
ou les déclencheurs `_1_03_FAILTRIGGER01`, `02`, `04`), et passe à `ChaseTwoSetup` quand `cbSchoolFlee` voit Davis au dernier nœud de
`_1_03_SCHOOLFLEE`. Avec `--suivre 6,3@3.4`, `1_03` n'échoue plus : Davis finit `_1_03_SCHOOLFLEE` à 18,51 s, `ChaseTwoSetup` le lance
sur `_1_03_FLEETOFOUNTAIN` (trajet 56, jusqu'au nœud 9 à 34,42 s) et crée `T_Chase2_MeetPeter`, `T_ChasePartTwo`, `T_RunFights`,
`L_MonitorTriggers`, `T_WaveMonitor`, `T_DoorMonitor`. `T_ChasePartTwo` attend le joueur dans `_1_03_DAVISREGISTERHIT`, une dalle
d'un mètre (z de 7,30 à 8,30) que la trace de Davis frôle 0,5 m plus bas : sans le sol du monde, l'outil y entre par
`--entrer _1_03_DAVISREGISTERHIT@29`, et le script pose Davis à `_1_03_DAVISBRAG` (34,45 s).
**Depuis le 26.11**, Davis court ses trajets au pas de ses animations (8,50 m/s) et le joueur le suit au pas de sa couche de Sprint :
mesuré, le joueur passe au-dessus de la dalle (dans son contour, de 0,17 à 0,71 m sous son bas, à 7,30 m) de 18,98 à 20,23 s ; il y entre donc à 19 s
(`--entrer _1_03_DAVISREGISTERHIT@19` dans les commandes qui suivent), et le script pose Davis à `_1_03_DAVISBRAG` à 21,81 s. Avec
l'entrée à 29 s, le joueur tombait à 0 point à 76,26 s (le piéton 5 n'était pas battu), sans que la mission échoue (l'outil ne fait pas
échouer une mission quand le joueur meurt).

    build/outils/lancer_lua 120 --mission 1_03 --sans-cinematiques --suivre 6,3@3.4 --entrer _1_03_DAVISREGISTERHIT@19

La suite (02.11.2026) : `T_ChasePartTwo` attend que le joueur frappe Davis ou le bully 5 (`DavisGroupHitRegister` enregistre
`cbDavisGroupHit` sur eux deux à chaque image, `RegisterPedEventHandler`, l'événement 0 que la méthode du coup déclenche) ou
qu'il entre dans `_1_03_FIGHT1`. `--viser 5@35` (le bouton de verrouillage) et un `LightAttacks` à 38 s : le coup porte à 38,15 s,
le rappel pose `bDavisGroupHit` et `DavisBreakForGarage` lance Davis sur `_1_03_FLEEFROMFOUNTAIN` (trajet 55) et le bully 5 sur le
joueur (`PedClearObjectives`, `PedAttackPlayer`). Derrière Davis, le joueur entre dans `_1_03_DAVISRUN` (41,05 s) ; Davis file au
garage (`_1_03_FLEETOGARAGE`, trajet 54) et y attend, endormi, tourné vers le joueur (50,56 s). Les vagues de `WaveInit` attendent
le joueur dans `_1_03_FIGHT3` (derrière les tonneaux), `_1_03_FIGHT4` (le garage), `_1_03_FIGHT5` et `_1_03_LADDER_DROP`. Le bully 5
n'a pas d'arbre de l'IA (`1_03` ne lui en pose pas ; celui des `.idb`, `/Global/AI`, n'est pas posé par l'outil) : le geste réduit
de l'outil le fait rattraper et tuer le joueur à 62,67 s.

    build/outils/lancer_lua 120 --mission 1_03 --sans-cinematiques --suivre 6,3@3.4 --entrer _1_03_DAVISREGISTERHIT@19 \
      --suivre 5,0.8@35 --viser 5@35 --jouer /Global/Player/Attacks/Strikes/LightAttacks@38 --suivre 6,1@38.5

Le 03.11 (docs/suite.md) : les piétons reçoivent les arbres de leur modèle à la création (`FUN_00484d10` : `/Global/B_Striker_A` et
`/Global/AI` pour les bullies). Avec la même commande, Peter finit `FistShakeEnd` (27,59 s) ; le bully 5 attaque le joueur par la
banque `Combat` de `AI.act` (39,04 s) et tourne en `CombatLoco` ; le joueur reçoit les jetons de combat de ses agresseurs
(`FightToken`, `FUN_00486e40` : le bully 5 à 39,77 s) ; le bully 1, sorti de sa cachette par `T_RunFights` (45,24 s), puis le bully 5
prennent les droits d'attaque (62,20 et 66,83 s) et frappent par `/Global/B_Striker_A/Offense` (`LightAttacks`, `Windmill_L`,
`HeavyAttacks`, 6 et 8 points). Le joueur de l'outil ne riposte pas : il tombe à 0 point vers 98 s (`HitTree/KnockOuts`) et meurt par
la piste `Death` à 101,31 s. La suite est de le faire se battre (`--viser`, `--jouer`) pour entrer dans les vagues.

**La riposte (04.11.2026) : `1_03` se termine réussie à 148,90 s.** Lu dans `1_03.lur` : les vagues de `WaveInit` ne demandent
pas seulement d'entrer dans leurs déclencheurs. La vague des tonneaux (`barrelWave`, le bully 1, modèle 85, caché sur
`_1_03_BULLY3`) part quand le joueur, derrière Davis, entre dans `_1_03_FIGHT3` (45,24 s) ; les deux autres partent des portes du
garage. Chaque porte (`DoorsInit`) a un déclencheur, que `DoorsAssociateDavis` attache à Davis : quand Davis en sort
(`L_MonitorTriggers`, l'événement 3), `DavisExitDoorTrigger` la ferme et allume son corona ; le dessin du corona
(`PlayerIsInAreaXYZ(…, 0.75, 7)`) ne compte pas, c'est `cbDoorOpened`, qu'appelle la piste `Script` du nœud
`…/ParametricDoor/POpenUp/PedPropActions/#3be30de2/LiftOpen/success` quand le joueur soulève la porte, qui lance
`GarageFight` (porte 1 : le bully du garage, modèle 145, et Davis qui file sur `_1_03_FLEEGARAGE`) puis `FinalFight` (porte 2 :
les deux gardiens, 146 et 147, et Davis qui monte sur les tonneaux). Les vagues mortes (`F_PedIsDead`), Davis (200 points,
`cbDavisHit` sur l'événement 0) tombe au troisième coup du joueur : `CutsceneDavisBegs` (`FallOffBarrels/NewFall`, dont les
pistes `Script` appellent `cbBobbleDone` et `cbFallDone`, puis `PlayerPickupSlingshot`) et `MissionSucceed`. Dans le jeu, Davis
est frappé de loin (les briques, armes 311 et 315 que `T_BossBattleTutorial` attend) ; l'outil, sans projectiles, fait porter le
coup sur la cible verrouillée sans regarder la distance : le jab tient lieu du jet.

    R="--suivre 1,0.8@60 --viser 1@60 --frapper 1@61-68.5 --suivre 5,0.8@68.5 --viser 5@68.5 --frapper 5@69-80"
    P="/Global/1_03/ParametricDoor/POpenUp/PedPropActions/#3be30de2/LiftOpen/success:Act/Conv/1_03.act"
    R="$R --aller _1_03_DOOR1CORONA@80 --jouer $P@81"
    R="$R --suivre 4,0.8@82 --viser 4@82 --frapper 4@83-96"
    R="$R --aller _1_03_DOOR2CORONA@96 --jouer $P@97"
    R="$R --suivre 2,0.8@100.5 --viser 2@100.5 --frapper 2@101-108.5 --suivre 3,0.8@108.5 --viser 3@108.5 --frapper 3@109-116.5"
    R="$R --suivre 2,0.8@116.5 --viser 2@116.5 --frapper 2@117-122"
    R="$R --suivre 6,0.8@122 --viser 6@122 --jouer /Global/Player/Attacks/Strikes/LightAttacks@124,126,128"
    build/outils/lancer_lua 160 --mission 1_03 --sans-cinematiques --suivre 6,3@3.4 --entrer _1_03_DAVISREGISTERHIT@19 \
      --suivre 5,0.8@35 --viser 5@35 --jouer /Global/Player/Attacks/Strikes/LightAttacks@38 --suivre 6,1@38.5 $R

(sous zsh, `${=R}`.) **Depuis le 05.12**, les listes de jabs des vagues (douze sur le 1 de 61 à 67,6 s, onze sur le 5 de 69 à
75 s, douze sur le 4, douze puis quatre sur le 2, douze sur le 3) sont des `--frapper N@s1-s2` : un jab à s1, s1 + 0,6… tant que le
piéton a plus de 0 point de vie, jusqu'au geste suivant ; un jab coupé ou paré se rattrape, et le joueur, rendu à ses animations
(ses arrêts le portent, la manette se lâche avant), ne frappe plus un bully à terre. Le récit qui suit garde les instants d'avant.
Les bullies 1 et 5 meurent à 70,62 et 78,01 s (douze et onze jabs ; chacun tombe à 0 point, joue
`HitTree/KnockOuts` puis la piste `Death` environ 2,9 s plus tard ; un piéton à terre que l'outil frappe encore recommence son
`KnockOuts`, d'où l'arrêt des jabs à 0 point) ; la porte 1 s'ouvre à 81,02 s, le bully du garage (le piéton 4) meurt à 92,63 s ; la
porte 2 à 97,02 s, les gardiens (3 et 2) à 118,64 et 121,77 s, deux jabs sur le 2 manquant « dans son dos » ; `Chase2_HandleBarrelFight`
arme Davis (`PedSetTetherToPoint`, `PedSetWeapon(6, 303, 6)`, `PedCoverSet`) à 117,78 s ; les coups de 124, 126 et 128 s le mènent à
140, 80 puis 18 points, `CutsceneDavisBegs` part à 128,17 s (`PlayerSetControl(0)` : la manette de l'outil est coupée),
`Victory` finit à 138,01 s (le joueur a maintenant son arbre `/Global/Player`) et `MissionSucceed(true, false, false)` à 148,86 s.

**Les jabs sur Davis par `--frapper` (06.12.2026).** Les trois coups fixes de 124, 126 et 128 s deviennent `--frapper 6@124-130` ;
`--frapper` n'appuie plus quand le script a ôté la manette (`PlayerSetControl(0)`). Trois jabs portés, à 124,15, 124,74 et
125,33 s (140, 80 puis 18 points), `cbBobbleDone` à 126,36 s, `Victory` à 133,78 s (136,55 s avant) : **`1_03` se termine réussie à
146,12 s** (148,90 s avant).

La commande est celle de plus haut, où la dernière ligne de `R` devient :

    R="$R --suivre 6,0.8@122 --viser 6@122 --frapper 6@124-130"

**Les vagues par `--battre` (06.12.2026).** Les cinq passages d'un bully au suivant (68,5, 108,5 et 116,5 s, et les débuts de 60, 82
et 100,5 s) deviennent trois `--battre` (voir `1_07`) ; le joueur frappe le 2 jusqu'à sa chute avant de passer au 3. Les bullies tombent à
67,78 (1), 74,98 (5), 89,76 (4), 108,27 (2) et 116,06 s (3) ; 67,75, 75,73, 89,76, 107,75 et 115,76 s avant. `1_03` se termine réussie à
146,12 s comme avant (la fin de Davis ne bouge pas), aux briques à 147,97 s (148,10 s avant).

    R="--battre 1,5@60-80 --aller _1_03_DOOR1CORONA@80 --jouer $P@81 --battre 4@82-96 --aller _1_03_DOOR2CORONA@96 --jouer $P@97"
    R="$R --battre 2,3@100.5-122 --suivre 6,0.8@122 --viser 6@122 --frapper 6@124-130"

**La dalle de Davis par `--entrer-dessus` (06.12.2026).** `--entrer _1_03_DAVISREGISTERHIT@19` devient
`--entrer-dessus _1_03_DAVISREGISTERHIT@3.4` : dès le début de la poursuite, le joueur entre dans la dalle à la première image où il
est dans son contour, sa hauteur mise à part (l'outil n'a pas le sol du monde). Il y passe à 19,07 s, 0,38 m sous la position du
déclencheur (19,01 s avant, fixé) ; les bullies 1 et 5 tombent à 68,97 et 76,16 s (67,78 et 74,98 s avant), les autres comme avant ;
`1_03` se termine réussie à 146,12 s, aux briques à 147,97 s, comme avant.

**Les briques (05.11.2026) : Davis touché de loin.** `GetPointListSize` réelle, `CreateRespawnableBricks` (dans `ChaseOneSetup`) crée
les trois briques de `_1_03_PICKUPBRICKS` (le modèle 311, `PickupCreateXYZ(311, …, "BrickBute")`) à côté des quatre couvercles (315).
La riposte peut finir comme dans le jeu : après la dernière vague, au lieu des trois jabs sur Davis, le joueur va à chaque brique, la
ramasse, vise Davis et la lance (`--ramasser`, `--tirer`) :

    B="--aller 130.631,8.68252,6.16985@122 --ramasser @122.3 --viser 6@122.4 --tirer @122.6"
    B="$B --aller 127.722,16.6468,6.16985@124 --ramasser @124.3 --viser 6@124.4 --tirer @124.6"
    B="$B --aller 121.868,21.2301,6.09985@126 --ramasser @126.3 --viser 6@126.4 --tirer @126.6"
    (la commande de la riposte jusqu'à --frapper 2@117-122, puis $B à la place de la dernière ligne de $R)

Chaque brique (la fiche BRICK : 0,38 m par pas, 30 points) touche Davis sur ses tonneaux (123,72, 125,30 et 127,22 s : 140, 80 puis 18
points, `cbDavisHit`) ; `T_BossBattleTutorial` affiche `1_03_T02` quand le joueur tient la deuxième ; `CutsceneDavisBegs`, puis
`PlayerPickupSlingshot` met le lance-pierre en main (`PropSetInTransition`, `PropAttach`) : **`1_03` se termine réussie à 148,04 s**.

**Le rebond des briques** (12.11, séance 1) : avec le vol du moteur (`CVolProjectile::Deplacer`), la première brique, visée en z
10,18 m, touche Davis à 123,72 s en z 9,57 m (10,68 m avant) ; les trois briques rebondissent sur lui (le piéton 6, coefficient 0,75
contre un piéton) à 123,72 s, 125,30 s et 127,22 s, explosent à leur contact et sont détruites à l'image suivante. Les points ôtés
et la fin à 148,04 s sont inchangés.

**La durée du vol des briques** (12.11, séance 2) : la vitesse de départ d'un tir est celle du moteur (`CViseeTir::VitesseDepart`,
`FUN_0065f050` : la durée du vol tirée de la distance à plat, pas de la distance dans l'espace). La première brique touche Davis à
123,72 s en (128,86, 29,86, 9,50) au lieu de (128,88, 29,71, 9,57), la deuxième à 125,27 s au lieu de 125,30 s, et la mission aux
briques finit réussie à **147,97 s** au lieu de 148,04 s. La collision du monde (`CMondeCollision::Trajet`) ajoute deux lignes à
122,66 s (son chargement, à la première image du premier projectile) ; aucune brique ne touche le monde avant Davis.

## `1_04` (« The Slingshot ») (05.11.2026)

`1_04` s'enchaîne après `1_03`. Lancée seule (`build/outils/lancer_lua 120 --mission 1_04 --sans-cinematiques`), `MissionSetup` finit à
3,23 s (la cinématique `1-04` sautée, le dortoir puis `MainMap`) ; `main` crée Gary (le piéton 4, modèle 130, `STAT_GS_GARY`), donne
au joueur le lance-pierre (`GiveWeaponToPlayer(303)`, `GiveAmmoToPlayer(303, 30)` : 1 dans l'inventaire, le maximum de sa fiche, et des
billes sans fin) et lance Gary vers `_1_04_NEMESISPARKING` (objectif `1_04_OBJ01`). Lu dans `1_04.lur` (`main`, la fonction 4, appelle à
chaque image l'étape en cours, son upvalue 7) :

1. `F_StageOneGetToBus` : le joueur dans `_1_04_PARKING`. La cinématique de Gary (la fonction 13) pose Gary à côté du joueur
   (`PedGetOffsetInWorldCoords`), qu'il ne faut pas laisser en bouchon (un seul 0 arrêtait `main`).
2. `F_StageTwoShootTheBottles` (objectif `1_04_BOT`, `TutorialStart("Shooting")`) : casser au lance-pierre au moins trois des cinq
   vitres du bus (les entrées spec `tschool_BusWindow`, `…01` à `…04` de `tschool.ipb`, le modèle BusWindow, 1 point de vie), que
   `OnObjectBrokenCallback` reçoit par `RegisterHashEventHandler(haché, 3, …)` ; `PAnimDestroyedByPed` doit rendre le joueur ;
   `ObjectNumProjectileImpacts(_1_04_BOTTLEZONE, 304)` compte les marques des billes.
3. `F_StageThreeGetToField` (objectif `1_04_OBJ02`) : le joueur dans `_1_04_FIELDTRIG` ; Gary montre l'arbre (`1_04_TREE`).
4. `F_LaunchFieldBullies` : le joueur dans `_1_04_TREE2_TRIG` et dans l'arbre (`PedIsPlaying(gPlayer, "/Global/TreeClimb/Actions/ON_BOT")`,
   l'arbre `pxTree.cat` de Stream/World.img) ; six jocks (22 points de vie) et Burton.
5. `F_TreeAssault` : les jocks font leurs tours puis leurs sauts sur place ; `F_CheckHit` (`RegisterGlobalEventHandler(7, …)`) compte
   les coups de bille (`PedGetLastHitWeapon` rend 304) ; les six à 0 point, `F_CheckBullyAttacked` mène à `MissionSucceed`.

Avec l'outil :

    C=/Global/SlingShot/SlingShot/Actions/controller/Upperbody/#3da01ef7/Charge
    V="--arme 303@15 --viser-objet tschool_BusWindow01@16 --jouer $C@16.6 --tenir 8,0.7@16.6"
    V="$V --viser-objet tschool_BusWindow02@18 --jouer $C@18.6 --tenir 8,0.7@18.6"
    V="$V --viser-objet tschool_BusWindow03@20 --jouer $C@20.6 --tenir 8,0.7@20.6 --viser-objet -@22"
    A="--entrer _1_04_FIELDTRIG@26 --entrer _1_04_TREE2_TRIG@33 --jouer /Global/TreeClimb/Actions/ON_BOT:Act/Props/pxTree.act@34"
    T="--viser 10@53.00 --tirer @53.07 --viser 9@53.39 --tirer @53.46 --viser 8@53.64 --tirer @53.71 --viser 10@53.86 --tirer @53.93"
    T="$T --viser 7@54.00 --tirer @54.07 --viser 6@54.14 --tirer @54.21 --viser 9@54.28 --tirer @54.35 --viser 8@54.44 --tirer @54.51"
    T="$T --viser 5@54.58 --tirer @54.65 --viser 7@54.72 --tirer @54.79 --viser 10@54.86 --tirer @54.93 --viser 6@55.00 --tirer @55.07"
    T="$T --viser 9@55.14 --tirer @55.21 --viser 8@55.28 --tirer @55.35 --viser 5@55.42 --tirer @55.49 --viser 7@55.56 --tirer @55.63"
    T="$T --viser 6@55.70 --tirer @55.77 --viser 5@55.97 --tirer @56.04"
    build/outils/lancer_lua 90 --mission 1_04 --sans-cinematiques --entrer _1_04_PARKING@10 $V $A $T

**Depuis le 26.11**, les jocks suivent leurs trajets au pas de leurs animations et font leur première séance d'exercice
(`PedSetActionNode(N, "/Global/Ambient/Scripted/Workout")`, au nœud 1 de leur trajet) de 52,63 à 53,99 s au lieu de 71,51 à 74,38 s ; chaque
tir garde son écart au début de la séance de sa cible, et deux tirs se suivent d'au moins 0,14 s (`--viser`, puis `--tirer` 0,07 s
après ; le dernier tir, sans `--viser` avant, vise le piéton 5). Les dix-huit billes portent, le sixième jock tombe à 0 à 56,36 s et
**`1_04` se termine réussie à 60,75 s**.

**La rafale (06.12.2026).** Les dix-huit tirs de `T` (tirs104.py) deviennent une règle : `--mitrailler 5,6,7,8,9,10@52-60`
vise puis tire 0,07 s plus tard, un tir toutes les 0,14 s, sur les six jocks à tour de rôle, chacun dès qu'il a été vu dans sa
séance (`/Global/Ambient/Scripted/Workout`) et tant qu'il a plus de 0 point. Vingt-six tirs, de 52,77 à 56,89 s ; le sixième jock
tombe à 0 à 56,86 s, `M_PASS` à 59,20 s : **`1_04` se termine réussie à 61,25 s**.

    T="--mitrailler 5,6,7,8,9,10@52-60"
    build/outils/lancer_lua 90 --mission 1_04 --sans-cinematiques --entrer _1_04_PARKING@10 $V $A $T

Depuis le 25.11, tous les tirs partent 1,40 s plus tôt qu'avant (73.28 → 71.88, etc.) : les piétons avancent du déplacement
de leurs animations (commits 6d39825 et a73c445), les jocks finissent leur trajet de 1,82 à 1,91 s plus tôt, et un tir lâché
pendant leur JOCK_JJ_IN (0,57 m en 9 images) visait trop loin devant eux (l'avance sur la cible qui bouge). Le récit qui suit
garde les instants d'avant le 25.11.

(sous zsh, `${=V}`…) Le joueur prend le lance-pierre au HUD (`--arme`, 15,05 s : `Weapons/SelectActions`, `PropGetDesired`,
`PropAttach`, son contexte `/Global/SlingShot`), casse les trois vitres (17,52, 19,50 et 21,52 s : la bille part 1 m au-dessus de ses
pieds 0,04 s après le lâcher du bouton et touche la vitre visée 0,16 s plus tard), suit Gary au terrain, monte dans l'arbre et tire depuis lui, pendant leurs sauts
(73,23 à 79,13 s : trois secondes chacun), trois billes de 9 points sur chacun des six jocks ; le sixième tombe à 0 à 78,14 s, Burton
s'en prend au joueur (`F_BurtonPissed`), `MinigameSetCompletion("M_PASS")` à 80,49 s et `MissionSucceed` à 82,50 s : **`1_04` se
termine réussie à 82,53 s** (81,05 s le 05.11). Les jocks qui font leurs tours ne sont pas touchés : la bille part vers la position du piéton au moment du tir.

**Les poignées** (07.11, séance 3) : `AreaClearAllPeds` (10,06 s) détruit les trois joueurs de foot que `F_FootballFieldThread` a
rendus à la population ; les piétons créés ensuite prennent leurs cases et leurs poignées baissent de 3 : les jocks sont les piétons 5 à
10 (8 à 13 plus haut et le 05.11), Burton le 11. La commande ci-dessus est refaite avec elles.

**La charge du lance-pierre** (06.11, séances 6 et 7) : la feuille `Charge` de SlingShotActions.cat (`SLNG_CHARGE_T`) pose la charge
de l'objet arme à 0 (`WeaponSetCharge`) et la fait monter à chaque image (`WeaponIncrementCharge` : la moitié du pas pour le
lance-pierre, 0,0165 par image) ; `WeaponFire` la lit, bornée à [0, 1], et la remet à -100. La commande ci-dessus joue la feuille
`Charge` en tenant le bouton 8 pendant 0,7 s (`--tenir 8,0.7`) : le joueur le lâche à 17,32, 19,30 et 21,32 s, la branche `Release`
passe aussitôt, et chaque bille part avec une charge de 0,37 (0,87 m par pas, 28 points) ; elles cassent les vitres à 17,52, 19,50 et
21,52 s, et `1_04` finit toujours à 82,53 s.

**Le haut du corps** (07.11, séance 1) : `Default_KEY` de `/Global/SlingShot` lance ses spawn `../Locomotion` et `../Actions`, qui ont
maintenant leur contrôleur (`CActionController::arbreDesLances`) ; celui des Actions joue `WAIT` dès 15,08 s. Avec le bouton 8 tenu seul
(`--tenir 8,1.0@16.3`, sans `--jouer`), `WAIT` passe à `Controller`, `UpperBody` entre dans `Aim` puis dans la feuille `Charge`, et la
première bille part à 17,36 s (27 points) et casse la vitre à 17,52 s ; mais le contrôleur d'`UpperBody` s'arrête après `AimOut`
(17,79 s : son spawn a l'octet +0x29 à 0) et les appuis suivants ne tirent plus. La commande garde donc `--jouer` (et `--tirer` pour les
jocks).

**Le haut du corps, suite** (09.11, séance 1) : la piste spawn meurt désormais quand son contrôleur est vide sans l'octet +0x29
(`FUN_005f72e0` rend 0), et une piste spawn à l'octet +8 retient son nœud tant qu'elle vit : `Controller` (Spawn `./UpperBody`, +8 = 1)
finira avec son haut du corps et sa Sequence `../` le rendra à la banque. Mais l'essai au seul bouton 8 (`--tenir 8,0.7` à 16,6, 18,6
et 20,6 s, sans `--jouer`) bute plus tôt : `Controller` part à 16,63 s dans la piste spawn de `Wait` (#0bb98aa5), la bille à 17,36 s
casse la vitre 1 à 17,56 s, puis le contrôleur d'`UpperBody` reste dans `AimOut/default` (17,79 s) : son animation retenante
`C_PLAYER\SLNG_2IDLE_T` (`W_Slingshot.agr` n° 2) n'a pas de durée dans l'outil (absente de MAINPED.HXD, la seule lue, et de
SLINGSH.HXD), la feuille ne finit pas, le contrôleur ne se vide pas ; les boutons de 18,61 et 20,62 s ne tirent pas et la mission ne
finit pas en 90 s. La commande garde `--jouer`.

**Le haut du corps, fin** (11.11, séance 1) : ce diagnostic était faux. `C_PLAYER\SLNG_2IDLE_T` est dans MAINPED.HXD (l'enregistrement
715, 0,3333 s) et l'outil lisait sa durée ; ce qui manquait est dans le contrôleur d'actions : à la fin d'un nœud sans suite il se vide
(`FUN_005f49a0`), et la durée d'un nœud ne vient que des pistes à l'octet +8 (`FUN_005f4230`) : la feuille `AimOut/DEFAULT` finit à
0,0333 s (le champ 44 de son animation retenante) et non après `C_PLAYER\BLOCK` (1,1667 s, sans l'octet). Le contrôleur d'`UpperBody`
se vide, sa piste spawn meurt, `Controller` finit par sa Sequence `../` et repart au bouton suivant. L'essai au seul bouton 8 (`--tenir
8,0.7` à 16,6, 18,6 et 20,6 s, sans `--jouer` du nœud `Charge`) casse les trois vitres à 17,56 s, 19,54 s et 21,55 s (les billes
partent à 17,36 s, 19,34 s et 21,35 s ; `AimOut` commence à 17,79 s, l'attente #0bb98aa5 revient à 17,89 s) et la mission finit réussie
à 82,53 s, comme avec la commande ci-dessus, qui reste la référence des mesures. Au contact, une bille dit maintenant son choc
(`FUN_004d3860`) : avec la commande de référence, l'explosion de rayon 0,001 m est posée à 17,52 s et finie à l'image suivante, 17,56
s, avec le stimulus 2 du tireur et l'effet `Slingshot_Hit`.

**Le vol et le rebond des billes** (12.11, séance 1) : le vol d'un projectile est celui du moteur (`CVolProjectile::Deplacer`,
`FUN_00469760` ; la gravité +0x230 × 0,008 par pas, `FUN_004494d0`), avec l'air (`FUN_004698c0`) et le contrôle du repos
(`FUN_00469a20`). Les chocs sont un peu plus bas qu'avant (la bille de 17,36 s, visée en z 7,60 m, touche la vitre à 17,52 s en z
7,58 m au lieu de 7,68 m : la visée de l'outil reste une parabole continue, le départ du tir `FUN_0065e880` n'étant pas recréé). Un
projectile n'est plus retiré à son contact : il recule et rebondit (`CVolProjectile::Recul`, `Rebondir`, la part du projectile dans
la fonction `0046ca40`). La mission écrit vingt et un rebonds : sur les trois vitres à 17,52 s, 19,50 s et 21,52 s (coefficient 0,3,
l'élasticité de la fiche de la bille ; à 17,52 s la vitesse (-0,186, 0,840, 0,086) devient (0,052, -0,236, -0,096) m par pas), puis
dix-huit sur les piétons 5 à 10, de 74,08 s à 78,11 s (coefficient 0,75). Chaque bille explose à son contact (rayon 0,001 m) et est
détruite à l'image suivante : aucune ne vole après son rebond. La mission finit réussie à 82,53 s, inchangée.

**Le sol, la vitesse de départ et le freinage** (12.11, séance 2) : l'outil a la collision du monde (`CMondeCollision::Trajet` ;
zone 0 : 3 243 placements posés, 97 905 triangles, 863 sphères ; deux lignes « la collision du monde » à 17,39 s, la première image
de la première bille). La première image d'un vol ne compte pas le monde (supposé : le moteur part de la douille de l'arme, l'outil
du point du tireur, qui se tient dans le volume « treeclimbbranch » au tir de 73,36 s). Avec la vitesse de départ du moteur
(`FUN_0065f050`) puis le freinage d'un projectile de genre 7 (la fiche « DodgeballPhysicsButes » de `Globals.cat` ; la bille, sans
nom de fiche, prend celle par défaut : × 0,998 par image dès 0,05 m par pas), les trois vitres sont touchées aux mêmes instants
(17,52 s, 19,50 s et 21,52 s) à 0,837, 0,854 et 0,857 m par pas (0,840, 0,857 et 0,860 avant) ; le tir sur le piéton 10 arrive à
74,12 s au lieu de 74,08 s ; les explosions de 75,04, 75,87 et 76,66 s sont en y −92,15 m. La mission écrit toujours vingt et un
rebonds et finit réussie à 82,53 s, inchangée. Aucune bille de la mission ne touche le monde : toutes explosent sur une vitre ou
un piéton. **Hors mission**, le repos se voit enfin : `build/outils/lancer_lua 40 --mission 1_04 --sans-cinematiques --entrer
_1_04_PARKING@10 --donner 302@15 --tirer @16.6` tire la balle 302 à 16,63 s ; elle touche le mur « nogo_tschoolnop » à 17,06 s, le
sol « fgrd_sc1b18 » à 17,36 s (« premier contact au sol ») et « est au repos » à 17,98 s en (175,48, 7,95, 5,48).

Le 13.11 (séance 1), les projectiles de l'outil passent par le balayage d'une liste recréé (`FUN_0046c4b0`,
`CVolProjectile::BalayerListe`) : à chaque image, pour chaque projectile, l'outil fait une liste des piétons vivants, des objets
cassables et du monde, et le code recréé choisit le contact le plus proche ; un projectile ne touche plus jamais son tireur
(`FUN_004761a0`), au lieu d'être épargné 200 ms. Le test de collision lui-même reste celui de l'outil, supposé. La mission ne
change pas d'une ligne : ses 110 lignes de projectile sortent les mêmes par le balayage recréé, les trois vitres aux mêmes
instants, vingt et un rebonds, réussie à 82,53 s ; l'essai hors mission ci-dessus non plus (le repos à 17,98 s). Aucun tir de la
mission ne recroise son tireur : la ligne « le projectile N traverse son tireur, le piéton P : le balayage l'écarte
(FUN_004761a0) » n'y sort pas.

Le 13.11 (séance 2), le monde de l'outil passe par le test général de collision du binaire (`FUN_0056c770`, `TesterMonde`) et le
test d'un projectile par la méthode +0xa4 d'un `CProjectile` (`FUN_0046a340`) : un contact de surface 0x41 n'en est pas un. Dans
l'essai hors mission ci-dessus, **le mur « nogo_tschoolnop » porte la surface 0x41** : la balle 302 le traverse à 17,06 s (« le
projectile 0 traverse une surface 0x41 du monde (FUN_0046a340) »), touche le sol « fgrd_nd_sc1op » à 17,19 s en (175,48, 12,08,
6,07) (« premier contact au sol ») et « est au repos » à 17,85 s en (175,49, 12,66, 6,07) ; avec son modèle de collision (une
sphère de 0,055 m), son centre s'arrête à 5,5 cm au-dessus du sol, en (175,49, 12,52, 6,13), au même instant. La mission elle-même
ne gagne qu'une ligne, celle du modèle de collision de la bille (une sphère de 0,025 m) : aucun de ses projectiles ne touche le
monde (ses rebonds sont sur les vitres et les piétons), réussie à 82,53 s.

Le 13.11 (séance 3), les objets cassables passent eux aussi par le test général, avec leur modèle de collision posé par la
matrice de leur placement (`TesterObjet`), et la règle de la première image du vol est retirée. La bille (une sphère de 0,025 m)
touche les trois vitres du bus (« buswindow » : 4 triangles, un arbre de partition d'un nœud) aux mêmes instants, 17,52, 19,50 et
21,52 s, mais sur leurs triangles : elle rebondit selon la normale de la vitre (pour la première, (-0,185, 0,837, 0,086) →
(-0,056, -0,243, 0,067) m par pas au lieu de (0,052, -0,234, -0,097)), et traverse derrière elle une surface 0x41 du monde que la
sphère de 0,5 m cachait (« le projectile 0 traverse une surface 0x41 du monde »). Le tir de 73,36 s ne touche plus le volume
« treeclimbbranch » au départ (un triangle n'est touché que de face). Les vitres cassent, réussie à 82,53 s ; l'essai hors
mission est inchangé (le repos à 17,85 s en (175,49, 12,52, 6,13)).

Le 13.11 (séance 4), un piéton essayé par un projectile a le modèle de collision du binaire (`FUN_00572680`, `TesterPieton`) :
six sphères sur six os, à la pose du fichier .nif (supposé), au lieu de trois sphères de 0,35 m. L'outil écrit le modèle de
Gary à 17,36 s (au premier tir), ceux de dix piétons du terrain à 73,36 s (quatre ont leur fiche FightCollisionButes, les
piétons 5, 6, 10 et 11 ; six la fiche par défaut, les piétons 1, 2, 3, 7, 8 et 9) et celui de Jimmy à 73,59 s, chacun avec
le nom de ses six os (« 2 (Pelvis, le nœud Root Pelvis) »…). Les 18 rebonds d'une bille sur un piéton restent : le piéton 10
à la sphère 5 (un mollet), les piétons 5 et 6 à la sphère 3 (le petit bassin), les piétons 7, 8 et 9 à la sphère 0 (le
bassin) ; trois coups sur le piéton 8 viennent un pas plus tôt (75,04, 75,87 et 76,66 s au lieu de 75,08, 75,90 et 76,69 s).
Réussie à 82,53 s, inchangée. Dans `1_03` aux briques, les modèles des piétons 6 (GN_Bully02) et 7 (Peter) à 122,63 s et de
Jimmy à 122,86 s ; les trois briques touchent le piéton 6 aux mêmes secondes, 123,72, 125,27 et 127,18 s (sphères 5, 0 et
0), le point du choc et la direction du rebond changent ; réussie à 147,97 s, inchangée.

Le 13.11 (séance 5), rien ne change dans les missions : le lancer (`FUN_00562f10`, `FUN_00563f30`, `FUN_00563aa0` et son test
des sphères `FUN_00465a50`, le filtre `FUN_0045ed40`) est recréé sans appelant dans l'outil, et la correction de
`src/vehicles/Bike.h` ne touche pas l'outil. Les sept missions gardent leurs temps et leurs journaux, ligne pour ligne, à
chacun des cinq commits.

Le 16.11, les os des piétons que les projectiles testent sont posés par leur animation (docs/suite.md, « Fait ») : dans `1_04`
et dans `1_03` aux billes, chaque piéton testé écrit l'animation qu'il joue et la hauteur de ses six sphères ; dans `1_04`, des
rebonds de billes changent de sphère ou de vitesse (74,12 s à 76,69 s), mais les 18 coups au but restent (3 dans `1_03` aux
billes), et les sept missions gardent leurs temps à chacun des dix commits : 1_01 à 10,46 s, 1_02 à 132,92 s, 1_03 à 148,90 s
(aux billes 147,97 s), 1_04 à 82,53 s, 1_05 à 180,31 s, 1_06_01 à 61,81 s, 1_07 à 150,88 s. Les autres missions ne changent
pas d'une ligne : aucun projectile n'y teste un piéton.

Le 17.11, la suite de la pose des os (docs/suite.md, « Fait ») : dans `1_04`, un piéton dont le nœud n'a pas de piste Animation
garde celle du nœud quitté, le joueur en bas de l'arbre joue TREE\TREE_IDLE_B à 73,59 s (le nœud lancé par une piste Spawn), la
couche C_PLAYER\BALL_HOLD des piétons touchés sort sur 0,23 s (de 76,76 s à 77,91 s), et les animations à deux enregistrements
disent le groupe choisi. Le joueur reçoit STAT_PLAYER (200 points de vie, réserve de sprint 60) : chaque exécution l'écrit en
tête, le joueur immobile prend une autre feuille de IDLE (1 011 lignes changées dans `1_03`), et `PedSetHealth(0, 150)` n'est
plus appelé à 22,31 s de `1_02`. Les sept missions gardent leurs temps : 1_01 à 10,46 s, 1_02 à 132,92 s, 1_03 à 148,90 s (aux
billes 147,97 s), 1_04 à 82,53 s, 1_05 à 180,31 s, 1_06_01 à 61,81 s, 1_07 à 150,88 s.

Le 21.11, chaque piéton a son lecteur d'animations, mis à jour à chaque image (docs/suite.md, « Fait ») : dans `1_04`, 141
lignes « le piéton N joue … » changent. Chaque animation est lue une image plus tôt (une place n'avance pas à sa première
image : à 17,36 s le piéton 4 joue F_BULLY\IDLE à 1,23 s au lieu de 1,26 s), le poids monte par pas d'image (à 73,36 s le
piéton 10 joue F_JOCKS\JOCK_JJ_IN au poids 0,33 depuis C_PLAYER\RUN gardée à 0,65 s), un coup au fondu de 0,03 s est installé
en une image (C_PLAYER\HIT_HEAD_JAB au poids 0,99 à 74,15 s), la couche 3 C_PLAYER\BALL_HOLD dit son poids et son sens
(« poids 0.33 en entrée » à 75,90 s, « poids 0.86 en sortie » à 76,79 s), et le piéton 9 entre dans F_JOCKS\JOCK_JJ_IN sans
fondu à 74,02 s (sa course était à l'image d'attente de son tour). Dans `1_03` aux billes, 8 lignes changent de 0,03 s
d'instant. Les sept missions gardent leurs temps : 1_01 à 10,46 s, 1_02 à 132,92 s, 1_03 à 148,90 s (aux billes 147,97 s),
1_04 à 82,53 s, 1_05 à 180,31 s, 1_06_01 à 61,81 s, 1_07 à 150,88 s.

Le 22.11, tout piéton dont le nœud porte une piste Locomotion a sa couche de locomotion (AM_MotionTrack, docs/suite.md,
« Fait ») : les huit journaux gagnent les lignes « le piéton N prend une couche de locomotion », « reçoit son entrée n° … »
(l'animation, son seuil d'angle, ses quatre marques, sa vitesse naturelle), « la locomotion du piéton N : … cadence … »
(l'entrée choisie, son instant, la cadence, la direction, le poids, qui mène), « pose le pied » et « le pas du piéton N …
efface l'appui et joue le son … ». Dans `1_02` : à 2,18 s le piéton 2 marche sur C_PLAYER\FAT_WALK à la cadence 1,49
(1,40 m/s pour une vitesse naturelle de 0,94 m/s), pose le pied 0 à 2,54 s et le pied 1 à 2,87 s (son P_Walk). Dans `1_04`,
trois lignes « le piéton N joue C_PLAYER\HIT_HEAD_JAB » (75,08 s, 75,87 s, 76,72 s) disent « 2 couches gardées mêlées de la
plus ancienne à la plus récente ». Les sept missions gardent leurs temps (1_01 à 10,46 s, 1_02 à 132,92 s, 1_03 à 148,90 s,
aux billes 147,97 s, 1_04 à 82,53 s, 1_05 à 180,31 s, 1_06_01 à 61,81 s, 1_07 à 150,88 s) : la couche ne déplace personne.

Le 23.11, trois choses se voient de plus (docs/suite.md, « Fait »). **L'échelle du bassin** : les lignes « le piéton N
joue … » disent « est mis à l'échelle » quand le squelette du piéton n'a pas la taille de référence du groupe de l'animation
(`1_04` à 73,36 s : JK2nd_Juri_GS × 1,129, son bassin de 0,810 à 0,915 m ; `1_03` aux billes à 122,63 s : Peter × 0,894).
**La branche de 00613480** : chaque ligne « prend une couche de locomotion » finit par « sa mise à jour 00613480 prend la
branche commune : vitesse lue à l'assembleur ». **Le déplacement des animations** : deux lignes par couche de locomotion,
« le déplacement du piéton N sur les premières 1.02 s de sa couche de locomotion : ses animations rendent (x ; y ; z) m, soit
V m/s à plat ; la vitesse de la piste Locomotion donne D m, soit W m/s », puis « sur les suivantes, 1.02 s » : 122 et 89
lignes dans les huit journaux. Dans `1_01`, le piéton 1 rend 1,16 m/s à 5,61 s puis 1,37 m/s à 6,63 s, pour 1,38 m/s à la
piste ; le piéton 4, 5,21 puis 6,75 m/s, pour 6,75 m/s. Dans `1_05`, les piétons 7 et 6 (88,80 s et 94,31 s) ont une piste
sans vitesse (−1) et des animations à 3,29 m/s. Les sept missions gardent leurs temps (1_01 à 10,46 s, 1_02 à 132,92 s,
1_03 à 148,90 s, aux billes 147,97 s, 1_04 à 82,53 s, 1_05 à 180,31 s, 1_06_01 à 61,81 s, 1_07 à 150,88 s) : l'outil dit le
déplacement, il ne déplace toujours personne avec.

**Le déplacement par les animations (25.11).** Les piétons de l'outil avancent du déplacement que rendent leurs animations
(CPed::ApplyMoveSpeed, `FUN_0047d510`, `src/peds/DeplacementPieton.h`) quand l'outil ne les a pas déplacés lui-même à l'image
d'avant ; une ligne par nœud quitté le dit, « le piéton N a avancé de D m (x ; y) par ses animations sur K images (T s) du nœud
… » (1_03 à 23,50 s : Peter, 1,11 m sous PeterFistShake/PeterHit ; 1_04 à 73,66 s puis 71,84 s : chaque jock, 0,57 m sous
BeginWorkout). Les marches du pool, les courses du joueur, SeekEntityPosition et la laisse prennent pour pas ce déplacement
quand une piste Locomotion vit (`PasDuPieton`). La ligne « prend une couche de locomotion » finit par « le piéton reste
déplacé par ses animations (+0x1334 levé …) » ; « le déplacement du piéton N … » dit, pour une piste sans vitesse, la vitesse
naturelle fois la stat, et sur la première fenêtre ce que le fondu d'entrée donnerait depuis l'arrêt. Les temps : 1_01 à
10,46 s, 1_02 à 132,92 s, 1_03 à 148,96 s (aux billes 148,04 s), **1_04 à 81,15 s (avec les tirs ci-dessus)**, **1_05 à
193,61 s** (Algie, tenu en laisse, suit au pas de ses animations ; le combat finit ailleurs et la course finale est plus
longue), 1_06_01 à 61,81 s, 1_07 à 151,11 s.

**CombatLoco, FollowPath et la couche du joueur (26.11).** Les combats (CombatLoco) et les trajets (FollowPath) avancent au
pas des animations, et le joueur prend sa couche de locomotion (le spawn `../Locomotion` de Player.act a son contrôleur, la
couche va au rang 1) : les lignes « contrôleur du joueur, spawn : /Global/Player/Default_KEY/Locomotion/… » disent ses
passages (Idle, Run, Sprint), et « le piéton 0 prend une couche de locomotion » vient dans chaque mission (1_03 à 1,81 s :
Sprint/LocoTracks, 8,80 m/s). Trois commandes sont refaites (voir leurs sections) : `1_03` entre sur la dalle de Davis à 19 s,
`1_04` tire sur la première séance d'exercice des jocks, `1_05` bat le bully 3 avant le 2. La vérification compte aussi les
morts du joueur (l'outil ne fait pas échouer une mission quand il meurt) : 0 partout. Les temps : 1_01 à 10,46 s, 1_02 à
132,96 s, 1_03 à 148,90 s (aux billes 147,97 s), **1_04 à 60,75 s**, **1_05 à 181,70 s**, 1_06_01 à 61,81 s, 1_07 à 151,44 s.

**La rotation de l'image et la mort du joueur (29.11).** Les animations aux bits 6 et 7 (0xc0) passent par 006b6900 : leur
déplacement compte désormais (le coup lourd du joueur dans 1_06_01 à 46,10 s : 0,24 m au lieu de 0,08 m ; les piétons
frappés ou à terre de 1_05 et 1_07 glissent de WRITHE_BACK_GEN, HIT_KD_DROP, PUNCH_SLOP_1, GROUND_BOUNCE_LEGSUP). Leur
rotation est l'identité dans les sept missions (l'os ARROW n'y tourne pas) ; elle se voit dans un essai : 1_01 avec
`--jouer "/Global/GrappleLoco/#1b181a62/#562097bd/#0b57e31d/#0996cfd5:Act/GrappleLoco.act@5"`, « le piéton 0 a tourné de
−8,6° par la rotation de ses animations (006b6900) sur 0,20 s » à 5,25 s. La mort du joueur fait échouer la mission
(FUN_004311e0) : 1_01 avec `--jouer "/Global/HitTree/Standing/PostHit/BellyUp/#092ed020/KOReactions/#4ab3a523@5"` échoue
à 5,02 s (M_FAIL_DEAD). Les temps : 1_01 à 10,46 s, 1_02 à 132,96 s, 1_03 à 148,90 s (aux billes 147,97 s), 1_04 à
60,75 s, **1_05 à 186,12 s**, 1_06_01 à 61,81 s, **1_07 à 151,80 s**.

## `1_05` (« Save Algie ») (06.11.2026)

`1_05` s'enchaîne après `1_04`. Lancée seule (`build/outils/lancer_lua 90 --mission 1_05 --sans-cinematiques`), elle bouclait
dans `F_SetupWorld` (« `while not AreaDisablePatrolPath(PATH._SGD_PREFECT2) do Wait(0) end` ») : les rondes des préfets sont
recréées (`src/peds/Patrouilles`). Lu dans `1_05.lur` (`main`, la fonction 2 : `F_Intro`, puis `F_Stage1`, la boucle des étapes) :

1. `F_Intro` (la fonction 5) : les modèles, `F_SetupWorld`, `F_Stage1_Setup` (le premier bully, le piéton 4, modèle 99, invulnérable ;
   la bande de droite, 5 et 6, sur `_1_05_SPAWNBULLIESRIGHT` ; celle de gauche, 7 à 9 ; Algie, le piéton 10, modèle 4,
   `PedSetMissionCritical`, `PedRecruitAlly(gPlayer, Algie)`), l'objectif `1_05_MOBJ_01`.
2. `F_Stage1Objectives` (la fonction 15, à chaque image) : le joueur dans `_1_05_TRIGGERJOCKSNEARLIBRARY` lance le premier bully sur
   `_1_05_ROUTEFIRSTBULLY` ; au nœud 2, `F_Stage1FirstBullyAttacking` : il attaque Algie (`1_05_MOBJ_00`). Sous la moitié de
   `bullyMaxHealth` (sa santé de départ), il fuit sur `_1_05_ROUTEBULLYFLEENEW` ; au nœud 1, `F_routeBullyFleeNew` lance la bande de
   droite sur le joueur (la bande de gauche part si le joueur entre dans `_1_05_TRIGGERJOCKPACK` ou la frappe). Le premier bully mort,
   et les bandes lancées mortes : `F_UnlockStage2` (`1_05_MOBJ_02`, la minuterie de 180 s : la manquer, c'est `F_AlgiePissSelf`).
3. `F_Stage2` quand le joueur est dans l'école (`T_MonitorPlayerLocation` : `AreaGetVisible() == 2`) et la bande battue :
   `F_SetupInteriorPeds`, `T_Stage2_Locates`, `T_BathroomAntics`. Algie dans `_1_05B_BATHROOMSECONDFLOOR` (ou dans les toilettes du
   premier étage, où deux jocks attendent) : `F_CutAlgieToStall`, `F_StopTimer`, `F_EncounterBathroomSecondFloor` ; Algie dans la
   cabine, `F_BathroomSequence` (Eunice et le piéton 11 sortent, deux bullies tendent une embuscade), la salle vide
   (`PedFindInAreaXYZ`, 12 m) et quinze secondes : la chasse d'eau, Algie au lavabo.
4. `F_Stage3` : Algie suit le joueur à son casier (`_1_05B_ALGIELOCKER`) ; `F_NIS_AlgieLocker` attend qu'Algie joue
   `/Global/NLockA/PedPropsActions/Interact/NPCGetItem/GetBooks/…/CloseDoor` (le casier, un objet animé du déclencheur `NLock02B06`,
   par `/Global/1_05/Anims/Rummage/Locker` : `TargetProp`, `PropInteract`), puis `MissionSucceed`.

Avec l'outil (sous zsh, `${=…}`) :

    build/outils/lancer_lua 200 --mission 1_05 --sans-cinematiques --courir 187.3,-132.2,6.1@5 \
      --suivre 1,0.8@12.5 --viser 1@12.5 --frapper 1@13.5-27 --suivre 3,0.8@27 --viser 3@27 --frapper 3@28-38 \
      --suivre 2,0.8@38 --viser 2@38 --frapper 2@39-59 \
      --courir 209.2,-73.3,6@59 --porte DT_tschool_SchoolFrontDoorL@66 --courir -675.8,-325.4,5.9@70 \
      --suivre 9,0.8@105 --viser 9@105 --frapper 9@106-117 --suivre 10,0.8@117 --viser 10@117 --frapper 10@118-155 \
      --courir -657.2,-293.5,5.9@155

**Depuis le 06.12**, `--battre` (voir `1_07`) : `--battre 1,3,2@12.5-59` et `--battre 9,10@105-155` à la place des cinq `--suivre`,
`--viser` et `--frapper` ; le bully 3 tombe à 30,43 s (35,94 s avant), le 2 à 38,21 s (45,74 s), le 10 à 120,55 s (124,74 s) : **`1_05`
se termine réussie à 185,62 s** (186,88 s avant).

    build/outils/lancer_lua 200 --mission 1_05 --sans-cinematiques --courir 187.3,-132.2,6.1@5 --battre 1,3,2@12.5-59 \
      --courir 209.2,-73.3,6@59 --porte DT_tschool_SchoolFrontDoorL@66 --courir -675.8,-325.4,5.9@70 \
      --battre 9,10@105-155 --courir -657.2,-293.5,5.9@155

**Depuis le 05.12** (`--frapper N@s1-s2` : un jab à s1, s1 + 0,6… tant que le piéton N a plus de 0 point de vie, jusqu'à s2), les cinq
listes de jabs comptées d'avant (`J1` = 13,5 à 24,3 s, dix-neuf jabs ; seize de 28, 39, 106 et 118 s) deviennent cinq `--frapper` : 62
jabs au lieu de 83, les bullies tombent de 1,8 à 3,6 s plus tôt et **`1_05` se termine réussie à 183,58 s**. **Depuis le 26.11**, le joueur
bat le bully 3 avant le 2 : quand le premier bully atteint le nœud 1 de sa fuite, `F_routeBullyFleeNew` lance `PedAttackPlayer(2, 1)` et
`PedAttack(3, 7, 1)` (le bully 3 sur Algie, le piéton critique) ; le joueur, qui court désormais au pas de sa couche de locomotion, arrive
autrement, et le bully 3 mettait Algie à 0 point (1_05_FAIL_01, 33,73 s) pendant que le joueur battait le 2. Le récit qui suit garde
l'ordre d'avant. Le joueur court à la bibliothèque,
Algie le suit (`TetherLoco`, 5,51 s) ; le premier bully attaque Algie à 12,08 s ; dix-neuf jabs (six manquent « dans son dos ») : il fuit
à 47 points (19,04 s), meurt à 27,32 s ; sa fuite lance les bullies 5 et 6 sur le joueur (25,11 s), morts à 40,00 et 50,98 s ;
`F_UnlockStage2` et `MissionTimerStart(180)` à 58,01 s. La porte de l'école à 66 s : Algie passe avec le joueur (`FUN_0048b970`), posé
dans le hall à 67,29 s ; `F_Stage2`. L'outil n'a pas de sol : le joueur court aux toilettes du second étage à 5,9 m de haut, pour
qu'Algie, qui s'arrête à 2,40 m de sa place et monte au même pas que lui, soit dans la hauteur de `_1_05B_BATHROOMSECONDFLOOR` (de 5,23 à
7,23 m) : `F_CutAlgieToStall` à 86,69 s, Algie dans la cabine à 91,64 s, la minuterie arrêtée ; l'embuscade (les bullies 12 et 13)
attaque à 104,54 s, morts à 117,97 et 129,99 s ; la chasse d'eau à 147,01 s, Algie au lavabo, puis `F_Stage3` : Algie suit de nouveau le
joueur, l'objectif `1_05_MOBJ_03` à 154,18 s. Le joueur court au casier (155 s) et entre dans `_1_05B_ALGIELOCKER` à 161,24 s :
`F_NIS_AlgieLocker` ; Algie suit `_1_05B_ROUTEALGIELOCKER`, et au nœud 1 (163,15 s) `F_routeAlgieLocker` pose `SaveAlgieBooks` au casier
(l'objet animé de `NLock02B06`, créé quand le joueur est entré à l'école, 67,29 s ; il offre alors `/Global/NLockA/PedPropsActions/Interact/NPCGetItem`
aux piétons) et `/Global/1_05/Anims/Rummage/Locker` à Algie : `TargetProp` lui fait viser le casier (1,09 m), la piste `PropInteract`
(163,25 s) lui fait jouer l'action du casier, `GetBooks`, la fouille et `CloseDoor` (166,12 s) ; il prend ses livres (`NerdBooks`), s'éloigne
sur `_1_05B_ALGIEFLEE`, et le joueur joue `/Global/Player/Gifts/GetMoney` (168,50 s) : la prise met le joueur dans `Give_Seek` et Algie dans
`ReceiveWait`, qui passe dix secondes plus tard à `Give/Receive` ; son `PlayOnTarget` fait jouer `Give/Give` au joueur (178,60 s ; l'outil
prend le partenaire de prise, faute du composant de visée des piétons de l'IA) ; l'écran `M_PASS` (182,62 s), les messages de respect,
le fondu et **`MissionSucceed` : `1_05` se termine réussie à 185,20 s**.

**Les poignées** (07.11, séance 3) : `AreaClearAllPeds` (3,43 s) détruit les trois joueurs de foot que `F_FootballFieldThread` a
rendus à la population ; les piétons créés ensuite prennent leurs cases et leurs poignées baissent de 3 : les bullies de `F_Stage1_Setup`
sont 1, 2 et 3 (4, 5 et 6 plus haut), Algie le 7 (10), l'embuscade 9 et 10 (12 et 13). La commande ci-dessus est refaite avec elles ;
l'objectif de la fin (`1_05_MOBJ_03`) passe à 133,95 s au lieu de 154,18 s, et `1_05` se termine réussie à 194,30 s.
Depuis le 11.11 (séance 1), elle se termine réussie à 180,31 s : les nœuds de coups reçus finissent avec leur animation retenante
(`FUN_005f4230`) et non avec leur piste la plus longue, les adversaires tombent plus tôt (la première piste `Death` à 26,63 s au lieu
de 27,32 s).

## `1_06_01` (« Get Help - Mission 1 ») (06.11.2026, séance 2)

`1_06_01` suit `1_05` dans la banque (`chap1.cat`) ; elle s'active, comme `1_05`, quand `1_04` est réussie (`MissionCond` sur le
haché de « 1_04 », 0x6a9d3c6 ; `TimeCond` de 8 h à 23 h, celle de `1_05` s'arrête à 19 h) et ne démarre pas seule (le champ 51 est nul) ; ses six missions (`1_06_01` et les
cinq `#3e2f5b3x` de la banque `1_06`) partagent le script `chap1\1_06_01.lua` et diffèrent par le nœud `Run` de leur entrée dans
`chap1.cat` (`Active/Run`), dont la piste `Script` appelle `F_SetStage(1)` à `F_SetStage(6)` au départ de `main` (`FUN_006abf20` →
`FUN_006ab510("Run")`). Lancée seule (`build/outils/lancer_lua 150 --mission 1_06_01 --sans-cinematiques`) :

1. `main` attend `bStageLoaded`, que `F_SetStage` pose (1,02 s) ; la cinématique `1-06` (au dortoir, zone 14) est sautée ; Gary (4) et
   Pete (5), recrutés et critiques, sont posés dans la cour (4,52 s).
2. `F_SetupRoutingToHobo` : l'objectif `1_06_OBJ01` (un `table.insert` du résultat de `MissionObjectiveAdd`, réel depuis cette séance),
   le marqueur de `_1_06BEGIN`, `T_GarySpeech` (quatre lignes de `M_1_06_01`) ; `F_RoutingToHobo` attend le joueur dans `_FIGHTINGAREA`.
3. La suite, lue dans `1_06_01.lur` : la cinématique `1-06B`, le clochard (`gHobo`) créé sur `_1_06BEGIN`, `F_SetupAchieveReceiver`
   (`1_06_OBJ02` : aller chercher le transistor par l'escalier `_STAIRCORONA`, `_LOWCORONA`, `_HIGHGROUND`, l'échelle
   `/Global/Ladder/Ladder_Actions`, les portes du bus `_BUSDOORS` par `PAnimIsOpen` et `PAnimOpenDoor`), `F_GoMeetWithHobo`
   (`/Global/1_06/1_06_Give/Give/GiveHobo_1_06`), puis l'entraînement au combat avec le clochard (`F_SetupMissionStageHoboFight`,
   `F_CorrectButtonPressed`).

Avec `--entrer _FIGHTINGAREA@14`, le joueur entre dans la zone du clochard à 14,03 s : la cinématique `1-06B` est sautée, le clochard
(le piéton 4, modèle 87, `STAT_HOBO`) est créé endormi devant le joueur (15,41 s), l'objectif `1_06_OBJ02` (le transistor) s'affiche à
15,97 s et `F_AchieveReceiver` attend l'objet 476 (`ItemGetCurrentNum`).

**Le transistor** (06.11, séance 3) est un collectible : la Radio 476 (`radio06` dans colctbls.dat, le type 1) posée par la seconde
section inst de `zone_school6.ipb` en (123,45, -9,06, 12,66), sur les hauteurs que l'échelle de `_LOWCORONA` mène à `_HIGHGROUND`.
gamemain rend les transistors indisponibles (`CollectiblesSetTypeAvailable(1, false)`, 0,17 s) ; `F_RoutingToHobo` les rend
disponibles (14,06 s) et la population change l'entrée en ramassage à 47,5 m du joueur ; pris au contact (1 m au plan, 2 m en hauteur,
l'octet +0x25 de la fiche Items/Radio), il compte un objet 476. Puis `F_GoMeetWithHobo` : à 2 m du clochard, `ItemSetCurrentNum(476, 0)`
et `GiveHobo_1_06` (la prise met le joueur dans `Give_Seek` et le clochard dans `ReceiveWait`), le fondu ; `F_SetupMissionStageHoboFight`
recrée le clochard dans `_RINGAREA` (`Hobo_Blocker`), et `F_SetupNextMove` pose la leçon : `ButtonHistoryAddSequence(6, true)` (le bouton
6 tenu, 750 ms par pas), trois répétitions. Dans le mode de l'arbre (`ButtonHistoryEnableActionTreeInput(true)` dans `MissionSetup`), la
piste `ActionRegisterButtonHistory` d'un coup chargé du joueur rapporte (6, 3) : la séquence réussit, `F_PassedCallback`, et `main`
compte la répétition ; sans coup, elle échoue toutes les 0,76 s et `F_FailedCallback` la fait reposer. Avec l'outil :

    C=/Global/Player/Attacks/Strikes/LightAttacks/#3f638a76/Release/HeavyAttacks/#775a9ffc:Act/Player.act
    build/outils/lancer_lua 90 --mission 1_06_01 --sans-cinematiques --entrer _FIGHTINGAREA@14 \
      --courir 123.9,-2.5,6.06@17 --courir 123.45,-9.06,12.66@25 --suivre 4,0.8@28 --jouer $C@46,47.5,49

Le joueur court à l'escalier, puis au transistor en ligne droite (l'outil n'a ni sol ni échelle), le prend à 26,86 s (le rappel
`CB_CollectibleCollected` de main.lur), rejoint le clochard (36,63 s), le don, la leçon à 44,85 s ; trois coups chargés (46,00, 47,52 et
49,01 s) font les trois répétitions : `1_06_MOVEUNLK01`, `F_FirstMissionEndCutscene` (le joueur suit `_ENDCUTSCENEPATH`), et
**`MissionSucceed` : `1_06_01` se termine réussie à 61,81 s**.

## `1_07` (« Defend Bucky ») (06.11.2026, séance 3)

`1_07` suit `1_06_01` dans la banque (`MissionCond`, `MissionCond`, `TimeCond`) et ne se lance pas seule après elle : l'outil la lance
(`build/outils/lancer_lua 120 --mission 1_07 --sans-cinematiques`). Elle bouclait sur `PAnimRequest(555)` (la caisse à outils `ToolBox`
10003 du déclencheur 555), un bouchon ; réelle, `main` crée ses objets animés par `PAnimCreate` (un bouchon : 555, la grille 544, les
portes 557 et 558, que `PAnimSetActionNode` met sur `/Global/1_07/ParametricDoor/…/DoorOnGround`), la planche `SC_SK8Board`
(`CreatePersistentEntity`, un bouchon), Bucky (le piéton 4, 300 points, sa barre de santé) et deux bullies (146 et 99, l'un à la batte),
pose le joueur et `1_07_command` (4,52 s) ; `T_ObjectiveMonitor` ôte 25 points à Bucky toutes les cinq secondes tant que le joueur n'est pas
près de lui (`PedFindInAreaObject(4, 2)`), et `1_07` échoue à 64,55 s (`1_07_BUCKYKO`).

**La défense de Bucky** (06.11, séance 4) : `PAnimCreate` est réelle (la caisse, la grille et les portes ont leur objet), comme
`PedFindInAreaObject` (`T_ObjectiveMonitor` trouve Bucky et le met dans `/Global/1_07/Idle`). L'objectif `objReachBucky` réussit quand le
joueur passe `_1_07_GATE_T` puis `_1_07_GATETRIG` ou `_1_07_FIGHTTRIGGER` (`F_ReachedBucky`) ; `objDefeatEnemies` attend
`F_MissionSpawnerFinished`. Avec l'outil :

    LA=/Global/Player/Attacks/Strikes/LightAttacks
    P=/Global/1_07/ParametricDoor/POpenUp/PedPropActions/#3be30de2/LiftOpen/success:Act/Conv/1_07.act
    J(a) = seize instants de 0,6 s en 0,6 s depuis a
    build/outils/lancer_lua 160 --mission 1_07 --sans-cinematiques --courir 157.9,6.66,6.4@5 --courir 150.15,6.6,6.4@25 \
      --suivre 5,0.8@40 --viser 5@40 --jouer $LA@J(41) --suivre 6,0.8@51 --viser 6@51 --jouer $LA@J(52) \
      --suivre 7,0.8@62 --viser 7@62 --jouer $LA@J(63) --suivre 8,0.8@73 --viser 8@73 --jouer $LA@J(74) \
      --courir 124.1,12.3,6.1@87 --jouer $P@94 --courir 157.6,6.48,6.35@97

Le joueur court au portail puis à la grille ; Bucky est rejoint à 39,07 s (`1_07_Objective1`, la grille joue `CloseGate/PropClosed`,
deux bullies de plus, 85 et 102, l'un à la batte) ; les greasers 5 et 6 attaquent Bucky et le joueur (41,58 s). Seize jabs chacun : le
piéton 5 meurt à 53,00 s, le 6 à 63,99 s (`T_MonitorGreasers` : Bucky recruté, `1_07_Objective2` et le marqueur de la caisse à outils
à 64,15 s), le 7 à 74,98 s, le 8 à 86,00 s (la porte 558 passe à `Closed`, `T_DoorMonitor`). Au corona du garage, `LiftOpen/success`
appelle `cbDoorOpened` (94,02 s) et la porte s'ouvre aux piétons ; `F_MissionSpawnerFinished` n'a pas encore sa dernière étape à 160 s.

**La fin de `1_07`** (06.11, séance 5). Lu dans `1_07.lur` : l'étape de la mission est l'upvalue r53 de `T_MonitorGreasers` (1 après la
première vague, 2 après la seconde paire, 3 après la porte, 4 après la seconde vague) ; après la porte, `PedFollowPath(Bucky,
_1_07_TOGATEWAIT)` attend le drapeau r54 que pose `cbDoorOpened`, puis la seconde vague est créée (le 145 à la batte sur
`_1_07_SPAWNPOINT04`, le 102 sur `_1_07_SPAWNPOINT05`), l'étape passe à 3, Bucky suit `_1_07_TOTOOLBOX` avec `CB_GrabWhatever` et
`F_DoBuckyGrabbingNIS` le pose près de la caisse : au dernier nœud de `_1_07_TOTOOLBOXF`, `CB_GrabWhatever` lui fait jouer
`/Global/WProps/Peds/ScriptedPropInteract`, dont la condition `PropTargetInteractive` (2 m) lui fait viser la caisse, que
`/Global/ToolBox/Useable` offre aux piétons ; il s'en approche (`SeekEntityPosition` du genre 4, 1 m), la piste `PropInteract` lui fait
jouer `/Global/ToolBox/PedPropsActions/Interact/StartUsing` et il prend le circuit ; l'objectif `1_07_Objective3`. La seconde vague
n'attaque que quand le joueur entre dans `_1_07_FIGHTTRIGGER` (`F_MissionSpawnerFinished` à l'étape 3 appelle `F_SpawnerCallback` pour
chacun : `PedMakeMissionChar`, `PedRestrictToTrigger(_1_07_NOAMBIENTPEDS)`, `PedAttack` sur le joueur et sur Bucky) ; battue, l'étape
passe à 4 (`1_07_Objective4`) et la mission attend le joueur dans le pavé de 0,8 m autour du point 1 de `_1_07_PLYRDOOR` (157,646, 6,477,
6,354 ; la hauteur comprise). `objDefeatEnemies` réussit et `F_CompleteMission` joue `F_Peanut_Confontation` (le joueur force la grille,
`/Global/1_07/FakeTry/startOpen`, le clochard Bum arrive sur `_1_07_BUM`), `F_BuckyThanksThePlayer` (le clochard ouvre la grille,
`HoboOpenGate`, et part sur `_1_07_TOBUSPATH`), puis le don de la planche (`/Global/Give1_07/Give_Attempt` : la prise, `Player_Part2`
par le `PlayOnTarget` de Bucky), `SK8_Examine`, l'écran `M_PASS` et `MissionSucceed`. Avec l'outil (sous zsh, `${=…}`) :

    P=/Global/1_07/ParametricDoor/POpenUp/PedPropActions/#3be30de2/LiftOpen/success:Act/Conv/1_07.act
    build/outils/lancer_lua 200 --mission 1_07 --sans-cinematiques --courir 157.9,6.66,6.4@5 --courir 150.15,6.6,6.4@25 \
      --suivre 5,0.8@40 --viser 5@40 --frapper 5@41-51 --suivre 6,0.8@51 --viser 6@51 --frapper 6@52-62 \
      --suivre 7,0.8@62 --viser 7@62 --frapper 7@63-73 --suivre 8,0.8@73 --viser 8@73 --frapper 8@74-87 \
      --courir 124.1,12.3,6.1@87 --jouer $P@94 --courir 157.6,6.48,6.35@97 \
      --courir 135,27,6.1@103 --suivre 9,0.8@108 --viser 9@108 --frapper 9@109-120 \
      --suivre 10,0.8@120 --viser 10@120 --frapper 10@121-132 --courir 157.646,6.477,6.354@132

**Depuis le 06.12** (`--battre N1,N2,…@s1-s2` : sur chaque piéton, `--suivre N,0.8` et `--viser N` à l'instant où le joueur le prend,
les jabs une seconde plus tard toutes les 0,6 s, et le suivant dès que celui-ci est tombé), les instants de passage d'un bully au
suivant (51, 62, 73 et 120 s) disparaissent. Les bullies 6, 7 et 8 tombent à 55,57, 63,36 et 71,15 s (58,74, 69,76 et 80,75 s avant), le 10
à 123,55 s (127,74 s avant) : **`1_07` se termine réussie à 151,90 s**.

    build/outils/lancer_lua 200 --mission 1_07 --sans-cinematiques --courir 157.9,6.66,6.4@5 --courir 150.15,6.6,6.4@25 \
      --battre 5,6,7,8@40-87 --courir 124.1,12.3,6.1@87 --jouer $P@94 --courir 157.6,6.48,6.35@97 \
      --courir 135,27,6.1@103 --battre 9,10@108-132 --courir 157.646,6.477,6.354@132

**Depuis le 05.12**, les six listes de seize jabs (`J(41)`, `J(52)`, `J(63)`, `J(74)`, `J(109)`, `J(121)` : seize instants de 0,6 s en
0,6 s) deviennent six `--frapper` du même piéton jusqu'au geste suivant : douze jabs sur chacun (72 au lieu de 96), les six bullies
meurent 2,34 à 2,38 s plus tôt (le 5 à 49,93 s, le 10 à 129,92 s), `M_PASS` à 149,75 s et **`1_07` se termine réussie à 152,49 s**.

Après la porte (94,02 s), Bucky arrive à 1,00 m de la caisse (98,14 s), s'en sert (100,42 s) et prend le circuit (101,54 s) ; le joueur
reprend la main à 102,96 s, entre dans `_1_07_FIGHTTRIGGER` et la seconde vague l'attaque (105,77 s) ; seize jabs sur chacun : le piéton
9 meurt à 120,98 s, le 10 à 132,99 s, en laissant une santé (`PickupCreateFromPed`, 127,78 s) ; Bucky, renvoyé (`PedHasAlly`), se cache
(`/Global/1_07/Cower`, 121,01 s). Le joueur va au point de `_1_07_PLYRDOOR` : `F_CompleteMission` à 133,95 s, le clochard (134,51 s),
la grille ouverte (138,04 s), la prise du don (145,17 s), Bucky dit `THANKS_JIMMY`, `M_PASS` (148,73 s) et **`MissionSucceed` : `1_07`
se termine réussie à 151,47 s**.
Depuis le 11.11 (séance 1), elle se termine réussie à 150,88 s, pour la même raison que `1_05` (la durée d'un nœud par ses pistes
retenantes, `FUN_005f4230` : la première piste `Death` à 52,30 s au lieu de 53,00 s).

## Les sept missions au 05.12.2026 (le joueur rendu à ses animations)

Le 05.12 (séance du soir), le joueur avance de ses animations hors des gestes de l'outil (ses arrêts le portent ; la manette se
lâche à la distance voulue plus son glissement, et quand le piéton poursuivi meurt), PedVelocity est jugée, toutes les pistes
spawn du joueur ont leur contrôleur, le virage (00608220) tourne les piétons dont la piste Locomotion porte l'octet 40, et les
vagues de `1_03`, `1_05` et `1_07` sont frappées par `--frapper`. Les commandes sont celles des sections ci-dessus. Les temps :
`1_01` à 10,46 s, `1_02` à 133,78 s, `1_03` à 148,90 s (aux briques 148,10 s), `1_04` à 60,75 s, `1_05` à 186,88 s, `1_06_01` à
61,81 s et `1_07` à 152,00 s, toutes réussies, le joueur ne mourant dans aucune.

## Suite

1. Ce que `1_01` ne joue pas encore pour de vrai : les nœuds d'action (`PedSetActionNode` cherche le nœud dans
   l'arbre global, docs/cat.md, mais ne le joue pas) ; et les vraies vitesses de marche. Les cinématiques se jouent (docs/cinematiques.md),
   `CameraFade` est une durée qui court (docs/zones.md).
2. Fait : +0xc est l'AREACODE (docs/trigger.md), et la zone d'un point n'est que la
   destination d'une téléportation ; la zone visible est celle du gestionnaire de zones
   (docs/zones.md). Restent les portes du gestionnaire (les paires de +0x10) et qui les enregistre.
3. Fait : `MissionCond`, `TimeCond`, `ConditionFalse` (« Les conditions ») ; `1_02` s'enchaîne.
   Restent `ConditionGroup`, `DayCond`, `CurrentMission` ; ce que `FUN_006a8650` demande à la manette avant de lancer (`FUN_007386f0`, `FUN_007387b0`),
   et les champs 52, 56 et 60 de `MissionButtonTrigger` (1, 95, 81 partout).

Le 06.12, la sortie de l'outil ne dépend plus de sa construction (le journal des spawn reconnaît un contrôleur à son rang de
création), et les commandes perdent leurs instants calés à la main : les jabs de `1_02` et de la fin de `1_03` par `--frapper`
(le coup léger de l'arbre du joueur, jusqu'à la santé minimale du piéton, rien sans la manette), l'humiliation de `1_02` après
`HUMILIATEX`, les tirs de `1_04` par `--mitrailler`, les bullies de `1_03`, `1_05` et `1_07` par `--battre`, la dalle de Davis par
`--entrer-dessus`. Les commandes sont celles des sections ci-dessus. Les temps : `1_01` à 10,46 s, `1_02` à 114,94 s, `1_03` à
146,12 s (aux briques 147,97 s), `1_04` à 61,25 s, `1_05` à 185,62 s, `1_06_01` à 61,81 s et `1_07` à 151,90 s, toutes réussies,
le joueur ne mourant dans aucune.

Le 12.12, aucune commande ne change. Les journaux disent quand un piéton entre dans l'eau et en sort (la nage, src/peds/Nage.h) :
le joueur à (0 ; 0 ; 0) à 0,03 s, avant que le script le place, et des piétons que l'outil tient à z = 0 (dans `1_02`, les
piétons 2, 3 et 4), dans la mer de la zone 0 ; les pistes de Swimming/Base les rejoignent sans rien changer d'autre. La prise de
`1_02` reste jouée par la manette (`--jouer …/GrappleAttempt/GrappleSuccess/GIVE@54`) : PlayOnTarget, qui vise maintenant le
partenaire de prise, y prend encore la cible verrouillée (règle de l'outil, docs/suite.md) ; la clé du joueur empilée sur le
bully (57,06 s) change la suite du journal, pas la fin. Les temps : `1_01` à 10,46 s, `1_02` à 114,94 s, `1_03` à 146,12 s (aux
briques 147,97 s), `1_04` à 61,25 s, `1_05` à 185,62 s, `1_06_01` à 61,81 s et `1_07` à 151,90 s, toutes réussies, le joueur ne
mourant dans aucune.

Le 12.12 (séance 2), aucune commande ne change. Les alliés qui passent avec le joueur sont posés au sol (FUN_0048af70 puis
FUN_00473d10, src/peds/Pose.h) : dans `1_06_01` à 3,50 s, les alliés 5 et 4 en (272,90 ; −113,18 ; 6,18) et (272,60 ; −113,66 ;
6,18) au lieu de z = 6,5 ; dans `1_05` à 67,29 s, l'allié 7 en (−630,32 ; −323,93 ; −0,00). La collision du monde est lue à ce
moment-là. PedSetPosXYZ et PedSetPosPoint passent par FUN_005c74a0 (aucune pose sous −20 dans les sept missions). Les temps :
inchangés, toutes réussies, le joueur ne mourant dans aucune.

Le 12.12 (séance 3), aucune commande ne change ; `--battre` change de lui-même. Un bully qui pare (son nœud sous
Actions/Defence ou BlockHits) reçoit le coup lourd : la manette tient le bouton 2 une demi-seconde, LightAttacks/#3f638a76 passe
à Release/HeavyAttacks (#50275800, la feuille « Not MissionUnlocked … »), et le bully joue Defence/…/BlockHits/Breaker
(1_05 : le piéton 2 à 31,52 s ; 18 parades cassées dans 1_03, 8 dans 1_05, 3 dans 1_07). La poursuite d'un combat finit avec sa
fenêtre : dans 1_03 aux briques, le joueur ne court plus vers le piéton 3 après 122 s. Le coup reçu passe par HitTreeBase (ses
pistes rejoignent le nœud joué). Essayée sans être gardée : la prise de 1_02 au bouton 3 (`--suivre 1,0.8@53 --viser 1@53.9
--tenir 3,0.1@54`), qui porte par sa Collision à 54,12 s ; avec elle 1_02 échoue (docs/suite.md, point 0 b). Les temps : `1_01`
à 10,46 s, `1_02` à 114,94 s, `1_03` à 146,32 s (aux briques 148,17 s), `1_04` à 61,25 s, `1_05` à 180,44 s, `1_06_01` à
61,81 s et `1_07` à 152,13 s, toutes réussies, le joueur ne mourant dans aucune.

Le 15.12 (séance 1), aucune commande ne change et aucun temps ne bouge. La piste PedReset lâche maintenant le partenaire de
prise (00477320) : le joueur lâche le bully 1 de 1_02 à 85,37 s (après sa fuite), et le piéton 4 de 1_06_01 à 37,88 s (après
Give) ; le piéton 7 de 1_05 lâche le joueur à 175,43 s, le piéton 4 de 1_07 à 149,39 s (après leurs dons). Essayé sans être
gardé : la prise de 1_02 au bouton 3 avec ce lâcher et la règle de PlayOnTarget retirée : le bully saisi revient à sa
locomotion et son PedReset lâche la prise à 54,22 s, 1_02 échoue à 74,84 s (docs/suite.md, point 0 b). Les temps : `1_01` à
10,46 s, `1_02` à 114,94 s, `1_03` à 146,32 s (aux briques 148,17 s), `1_04` à 61,25 s, `1_05` à 180,44 s, `1_06_01` à
61,81 s et `1_07` à 152,13 s, toutes réussies, le joueur ne mourant dans aucune.

Le 15.12 (séance 2), aucune commande ne change et aucun temps ne bouge. La piste Collision d'une prise suit maintenant son nœud
de coup donné (+0x70) : seule la commande d'essai de la prise de 1_02 (`essai02.sh`, la prise au bouton 3) y passe ; le bully y
joue GrappleAttempt/RcvWait à 54,12 s et l'essai échoue à 85,47 s (74,84 s avant). Essayés sans être gardés : les PlayOnTarget
des nœuds exécutés (la commande gardée de 1_02 n'aboutit plus : le bully se relève après PushFwd/RCV), l'octet 535 de la
Collision (GroundKick garde le joueur, ses jabs de 73,36 s manquent le bully dans son dos) ; voir docs/suite.md, point 0 b.
Les temps : `1_01` à 10,46 s, `1_02` à 114,94 s, `1_03` à 146,32 s (aux briques 148,17 s), `1_04` à 61,25 s, `1_05` à
180,44 s, `1_06_01` à 61,81 s et `1_07` à 152,13 s, toutes réussies, le joueur ne mourant dans aucune.

Le 16.12 (séance 1), **`1_02` passe par la vraie prise** et sa commande change (docs/suite.md, point 0 b ; a460551) :

    G=/Global/Actions/Grapples/Front/Grapples
    build/outils/lancer_lua 160 --mission 1_02 --sans-cinematiques --porte DT_ischool_FrontDoorL@3 --entrer _GARYTRIGGER@6 --entrer _1_02_RUSSELTEASE@22.3 \
      --jouer /Global/HitTree/Standing/BlockHits@42 --jouer /Global/GlobalLoco/Locomotion/Combat/0_BLOCK_0:Act/Globals/GlobalLoco.act@45 \
      --demander 0@46 --sequence @48 --sequence @51 --sequence @53 --suivre 1,0.8@53 --viser 1@53.9 --tenir 3,0.1@54 \
      --tenir 2,0.1@54.6 --tenir 2,0.1@55.5 --tenir 2,0.1@56.4 --tenir 3,0.1@57.3 --tenir 3,0.1@61 --tenir 3,0.1@61.7 --tenir 3,0.1@62.5 \
      --tenir 2,0.1@65.5 --frapper 1@70-98 \
      --jouer /Global/Player/Social_Actions/HarassMoves/Humiliations/Humiliate_Init:Act/Player.act@84

Le bouton 3 est la prise et, dans la prise, la poussée ; le bouton 2 le coup dans la prise et le coup de pied au sol. Ce que
le journal montre : la Collision de GrappleAttempt porte à 54,12 s, le bully joue GrappleSuccess/RCV/Front à 54,15 s
(« JointDriver de 0 : le « dummy » de 1 tenu par celui de 0 »), le joueur entre dans Hold_Idle à 54,42 s ; les trois coups
(la séquence 6, 6, 6 réussie à 56,53 s) ; la poussée à 57,32 s (le bully joue DirectionalPush/PushFwd/RCV à 57,35 s et reste
couché à partir de 58,51 s) ; le bouton 3 de 61,02 s devant le bully couché (il joue BellyUpGetUp à 61,61 s : sans ce bouton
il ne se relève pas dans l'outil, docs/suite.md) ; la seconde prise à 61,81 s, la poussée à 62,50 s (PushFwd/RCV à 62,53 s),
le script tient le bully au sol (/Global/1_02/On_Ground) ; le coup de pied au sol à 65,50 s, qui porte à 65,70 s (le bully
joue GroundAndWallHits/On_Ground/BellyUp/RollAway, le joueur reste dans GroundKick jusqu'à 66,30 s) ; dix-neuf coups légers
de 70,03 à 80,82 s, le bully à 5 points à 80,98 s ; l'humiliation à 84,02 s ; le bully meurt à 94,28 s ; **`1_02` se termine
réussie à 118,93 s**. Restent posés à la main : les `--sequence` de 48, 51 et 53 s, la parade de 42 et 45 s, l'humiliation.
Ne sont plus dans la commande : les `--jouer` de GrappleSuccess/GIVE (deux), HitC/Charge, PushFwd et
GroundAttacks/Strikes/HeavyAttacks, et les `--sequence` de 56, 62, 63 et 66 s. Les autres commandes ne changent pas ; leurs
temps bougent par les stat à octet +9 maintenant jugées pour les piétons de l'IA (ed23dfa), les PlayOnTarget des nœuds
exécutés et l'octet +0x217 de la Collision (a460551). Les temps : `1_01` à 10,46 s, `1_02` à 118,93 s, `1_03` à 146,12 s
(aux briques 147,97 s), `1_04` à 60,92 s, `1_05` à 182,00 s, `1_06_01` à 61,81 s et `1_07` à 150,97 s, toutes réussies,
le joueur ne mourant dans aucune.

Le 18.12 (séance 1), aucune commande ne change : la méthode +0xa4 de CPed (FUN_0047ef50) et FUN_0047a5b0 sont recréées dans
src/peds/ContactPieton.h mais pas encore branchées dans l'outil (docs/suite.md, point 0 d). Les temps, mesurés à chacun des
sept commits de moteur, ne bougent pas : `1_01` à 10,46 s, `1_02` à 118,93 s, `1_03` à 146,12 s (aux briques 147,97 s),
`1_04` à 60,92 s, `1_05` à 182,00 s, `1_06_01` à 61,81 s et `1_07` à 150,97 s, toutes réussies, le joueur ne mourant dans
aucune.

Le 18.12 (séance 2), aucune commande ne change : les appelées de la méthode +0xa4 de CPed (FUN_0046b880, FUN_0047c980 et
FUN_0047c6d0, FUN_00569c70, FUN_00738530, FUN_004c0d70, FUN_004786d0) sont recréées mais pas branchées dans l'outil
(docs/suite.md, point 0 d). Les temps, mesurés à chacun des six commits de moteur, ne bougent pas : `1_01` à 10,46 s, `1_02`
à 118,93 s, `1_03` à 146,12 s (aux briques 147,97 s), `1_04` à 60,92 s, `1_05` à 182,00 s, `1_06_01` à 61,81 s et `1_07` à
150,97 s, toutes réussies, le joueur ne mourant dans aucune.

Le 20.12 (séance 1), aucune commande ne change. L'outil relève à chaque image les objets proches de chaque piéton
(FUN_0047a890) et appelle la sonde du joueur (FUN_0047fdb0, avec la méthode +0xa4 de CPed) en observation : elle n'agit sur
rien. Les journaux gagnent « les proches du joueur (FUN_0047a890) » (1_02 à 4,82 s ; 1_03 à 6,73 s, 19,07 s, 22,04 s,
102,99 s ; 1_05 à 63,33 s et 116,33 s ; 1_07 à 9,57 s, 18,02 s, 103,88 s), « la sonde du joueur (FUN_0047fdb0) touche
dpe_pumpkin » dans 1_05 à 117,35 s et 117,51 s, et ses passages par les listes des secteurs à chaque fondu ; la ligne « la
collision du monde » vient à 0,00 s. Les temps, mesurés à chacun des neuf commits de moteur, ne bougent pas : `1_01` à
10,46 s, `1_02` à 118,93 s, `1_03` à 146,12 s (aux briques 147,97 s), `1_04` à 60,92 s, `1_05` à 182,00 s, `1_06_01` à
61,81 s et `1_07` à 150,97 s, toutes réussies, le joueur ne mourant dans aucune.

Le 21.12 (séance 1), aucune commande ne change. La sonde du sol de 00481f20 (CSolDuPieton, src/peds/SolDuPieton.h) balaie à
la verticale et **agit sur la position du joueur** (8384e04) : dans `1_05`, de 117,35 s à 117,71 s, le joueur passe sur la
citrouille dpe_pumpkin (« la réponse de 00481f20 au contact (seconde sonde) pose le joueur en … » : z jusqu'à 6,195 au lieu
de 5,511), puis l'outil le rend au sol ; les instants de sa locomotion qui suivent changent un peu (de 117,74 s à 199,81 s),
la mission réussit au même instant. Les six autres missions ne touchent rien. Les lignes « passe par les listes des
secteurs » disent maintenant « le balayage FUN_0046c4b0 » (il est suivi, rien n'y touche). Les temps, mesurés à chacun des
neuf commits de moteur, ne bougent pas : `1_01` à 10,46 s, `1_02` à 118,93 s, `1_03` à 146,12 s (aux briques 147,97 s),
`1_04` à 60,92 s, `1_05` à 182,00 s, `1_06_01` à 61,81 s et `1_07` à 150,97 s, toutes réussies, le joueur ne mourant dans
aucune.

Le 22.12 (séance 1), aucune commande ne change. **La boucle des côtés de 00481f20 agit sur le joueur** (4875595) : il est
repoussé des piétons qu'il touche (« la boucle des côtés (00481f20) : n passe(s), dernier contact … ; le joueur est mis en … ») :
`1_02` 16 images avec contact (journal identique à celui d'avant), `1_03` 80 (aux briques 65), `1_04` 11 (identique), `1_05` 163
dont une repose à la position d'avant le pas (113,36 s, contre le piéton 9 ; le joueur ne passe plus sur la citrouille),
`1_06_01` 18, `1_07` 51. Les trajets du joueur s'en trouvent décalés : `1_03` réussit à 146,32 s au lieu de 146,12 s (aux
briques 148,17 s au lieu de 147,97 s), `1_05` à 182,29 s au lieu de 182,00 s, `1_07` à 151,73 s au lieu de 150,97 s ; `1_01`
à 10,46 s, `1_02` à 118,93 s, `1_04` à 60,92 s et `1_06_01` à 61,81 s ne bougent pas ; toutes réussies, le joueur ne mourant
dans aucune. Les conditions PlayerInTriggerVolume (`1_02`, `1_05`), InTriggerVolume (`1_01`, `1_03`, `1_04`) et
DamageFromBurningFire sont jugées (fausses) au lieu de -1. **La commande de la prise de `1_02` repose sur une liste inconnue** :
jugée fausse (sa vraie valeur dans l'outil), IsUsingDoor fait échouer `1_02` à 88,64 s ; elle reste jugée -1 (docs/suite.md,
point 0).
