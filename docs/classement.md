# Le classement des fonctions de bully.exe

Combien des 20 819 fonctions de `bully.exe` sont du code propre à Bully, et combien
viennent de bibliothèques qu'on ne recrée pas à la main. Établi le 21.12.2026 par
`tools/classer_fonctions.py` ; une ligne par fonction dans `docs/classement-fonctions.tsv`
(adresse, taille, catégorie, bibliothèque, confiance, preuve).

## La réponse

**Le code de Bully compte 14 463 fonctions et 3 102 418 octets** : 69 % de l'exe en
nombre comme en octets. Le dépôt en a recréé **1 464 (10,1 %) et 430 332 octets
(13,9 %)**, contre 7,1 % et 9,6 % sur l'exe entier.

En fourchette, avec la marge du contrôle par échantillon (au plus 7 % d'inlines de
bibliothèque encore comptés au jeu, voir plus bas) : le dénominateur est entre
**13 450 et 14 463 fonctions** (2,89 à 3,10 Mo), et le recréé entre **10,1 et 10,9 % des
fonctions, 13,9 et 14,9 % des octets**. La borne haute des octets est pessimiste : les
deux fonctions douteuses de l'échantillon font 12 et 18 octets.

Le reste de l'exe ne se recrée pas à la main :

- **Gamebryo 2.3** (le moteur de rendu, sans source publique) : 5 139 fonctions,
  1 216 199 octets, 27 % du code. Il se remplace (le dépôt a déjà son lecteur NIF dans
  `src/gamebryo`), il ne se recopie pas fonction par fonction.
- **Lua 5.0.2** : 293 fonctions, 39 623 octets. Déjà branché tel quel dans
  `tiers/lua-5.0.2` (`docs/lua.md`).
- **Le runtime C et la STL de Visual C++ 2005** : 600 fonctions, 99 191 octets. La
  libc et la STL de l'hôte les remplacent.
- **TinyXML** : 96 fonctions, 13 847 octets (version non établie). Source public.
- **Code généré par le compilateur** : 189 destructeurs d'objets statiques et funclets
  en fin de `.text`, 37 sauts vers la table d'import. Ils renaissent d'eux-mêmes quand
  le code qui les demande est recompilé.

J'ai ajouté une cinquième catégorie à celles du message de lancement, **« généré »**,
pour ces 226 fonctions : ce n'est ni du jeu, ni une bibliothèque, et les mettre en
« inconnu » aurait caché qu'on sait ce qu'elles sont.

## Le tableau des comptes

| Catégorie | Bibliothèque | Fonctions | Octets | Recréées | Octets recréés | Restantes | Confiance (sûr / probable / faible / inconnu) |
|---|---|---:|---:|---:|---:|---:|---|
| 3. Code de Bully | jeu + portage PC | 14 463 | 3 102 418 | 1 464 | 430 332 | 12 999 | 7 533 / 6 930 / 0 / 0 |
| 1. Source public | runtime C + STL (VC++ 2005) | 600 | 99 191 | 5 | 240 | 595 | 415 / 185 / 0 / 0 |
| 1. Source public | Lua 5.0.2 | 293 | 39 623 | 0 | 0 | 293 | 26 / 267 / 0 / 0 |
| 1. Source public | TinyXML | 96 | 13 847 | 0 | 0 | 96 | 9 / 87 / 0 / 0 |
| 2. Sans source | Gamebryo 2.3 | 5 139 | 1 216 199 | 8 | 288 | 5 131 | 496 / 4 641 / 2 / 0 |
| 5. Généré | destructeurs statiques, funclets | 189 | 9 453 | 0 | 0 | 189 | 1 / 188 / 0 / 0 |
| 5. Généré | sauts d'import | 37 | 222 | 0 | 0 | 37 | 37 / 0 / 0 / 0 |
| 4. Inconnu | | 2 | 40 | 2 | 40 | 0 | 2 inconnues |
| **Total** | | **20 819** | **4 480 993** | **1 479** | **430 900** | **19 340** | |

Les 15 fonctions recréées hors du jeu sont des fonctions de bibliothèque que `src/`
appelle ou refait sous leur vrai nom : 8 de Gamebryo (dont `0075ab30`, l'en-tête
NIF, et les calculs de matrice `0088a490`, `008a1f10`, `008b5f90`), 5 du runtime C
(`0085c4d0`, `0085c6ca`…), et les deux inconnues.

## La méthode

### 1. Les plages

L'éditeur de liens pose les fichiers objet à la suite : d'abord ceux du jeu, puis les
bibliothèques dans l'ordre de la ligne de commande. Les frontières, chacune posée par
une preuve :

| Plage | Contenu | Preuve de la frontière |
|---|---|---|
| `00401000`–`0073abb0` | le jeu et le portage PC | début de `.text` ; la dernière fonction, `0073ab40`, compare deux noms par `_stricmp`, ce que Lua ne fait pas |
| `0073abb0`–`00746430` | Lua 5.0.2 | `0073abb0` est l'index de pile de `lapi.c` (registre −10000, globales −10001), appelé par 31 voisines ; les messages de `ltablib.c` (`007433a0`), `lundump.c` (`00743900`…), `lvm.c` (`00744640`) se suivent dans l'ordre alphabétique des fichiers ; `00746180`–`007462e0` sont les cinq fonctions de `lzio.c`, le dernier |
| `00746430`–`00857000` | Gamebryo | `00748380` cite `NiD3DXEffectShaderLib`, `0075ab30` « Gamebryo File Format, Version 20.3.0.9 » ; NiApplication (`0082a270`), NiEntity (`00840860`, `008544a0`) |
| `00857000`–`0085ab5a` | TinyXML | `00857000` ouvre `TiXmlString` ; `00857230` « &#x%02X; », `008596c0` « <?xml », slots de `TiXmlDocument` |
| `0085ab5a`–`00877bc0` | runtime C et STL | premier saut vers l'IAT, puis les noms de bibliothèque de Ghidra (« Visual Studio 2005 Release ») jusqu'à `vcomp_fork` ; adresses non alignées, le style de libcmt |
| `00877bc0`–`008d8570` | Gamebryo (suite) | slots hérités de `NiDX9Renderer`, `00878d20` « D3D9.DLL », `0087c080` « NiDX9Renderer::Copy », `008ab0e0` « D3D10.dll », `008d17a0` « Stick 1 Vert » (NiInput) |
| `008d8570`–`008d9b9a` | runtime C | sauts d'import (RtlUnwind, D3DX…), `_strupr`, `_strlwr` |
| `008d9b9a`–fin | généré | `Unwind@008d9b9a`, puis les destructeurs d'objets statiques |

Les 414 fonctions nommées `lua…` par Ghidra ne sont **pas** Lua : ce sont les liaisons
du jeu (`lua_AreaIsDoorLocked`…), du code de Bully. La VM elle-même n'a aucun nom dans
l'index. Sa version, 5.0.2, se lit dans l'exe (la chaîne « Lua 5.0.2 ») et dans le
format des `.lur` (`docs/lua.md`). Le jeu n'embarque ni l'analyseur (`lparser`,
`llex`, `lcode`) ni `string`, `io` ou `loadlib` : les modules présents définissent
environ 390 fonctions dans le source (compte approché par motif), dont 293 restent après
l'inlining.

### 2. Les preuves propres à chaque fonction

- **Les octets** : un saut `ff 25` de 6 octets vers l'IAT (`008fc000`–`008fd000`) est un
  saut d'import. Quatre autres sauts `ff 25` (`00753230`…) passent par des pointeurs de
  `.data` : ils restent à leur plage.
- **Les noms** : liaison Lua (`docs/api-lua-tables.tsv`), nom posé par le dépôt
  (`docs/fonctions-nommees.tsv`), nom de bibliothèque reconnu par Ghidra.
- **Le RTTI** : une méthode d'une classe du jeu est du jeu ; une méthode d'une classe
  `Ni…` est de Gamebryo. Une classe du jeu dérivée d'une classe Gamebryo
  (`BullyNiDX9Renderer`, `BullyMain` sur `NiApplication`, `RwCamera` sur `NiCamera`,
  `Lines`, `TriShape`…) a ses surcharges dans la plage du jeu et hérite le reste : ses
  slots hors de la plage du jeu sont comptés comme des preuves pour Gamebryo.
- **La vtable posée** sur l'objet reçu (constructeur, destructeur).
- **Les chaînes** : les messages du source de Lua, ceux de Gamebryo (`Ni…`, D3D, shaders),
  ceux de TinyXML, et pour le jeu toute chaîne qui n'est pas un message de bibliothèque.
- **`src/`** : une fonction déjà recréée est du jeu si elle est dans sa plage.

### 3. Les inlines des en-têtes

Gamebryo, la STL et TinyXML définissent des fonctions dans leurs en-têtes ; le
compilateur les a émises dans les fichiers objet du jeu, surtout en tête de `.text`. Une fonction de la plage du jeu part avec sa
bibliothèque si elle ne pose que la vtable d'une classe `Ni…`, `std::` ou `TiXml…`,
si elle ne cite que des messages de la STL (« vector<T> too long ») ou des en-têtes de
Gamebryo (« NiRenderer::… > »), si elle n'est méthode que de classes de bibliothèque,
ou si, sans aucune preuve du jeu, Gamebryo ou TinyXML l'appellent (règle reprise
jusqu'à stabilité). 181 fonctions partent ainsi : 151 vers Gamebryo, 23 vers TinyXML
(dont des inlines de la STL qu'il appelle), 7 vers le runtime C ; 110 d'entre elles sont
entre `00401000` et `00410000`, une trentaine entre `00514000` et `0051a000`, une vingtaine
entre `005ac000` et `005af000`. Deux exceptions : l'allocateur global
du jeu (`GameMalloc`, `operator_delete`), que Gamebryo appelle mais qui reste au jeu,
et les crochets que Lua et le runtime C appellent (l'allocateur de Lua `005d7eb0`,
`WinMain` en `0043e680`), qui sont du jeu.

### 4. Le niveau de confiance

- **sûr** : une preuve propre confirme la plage ;
- **probable** : la plage seule classe la fonction, et ni le graphe d'appels ni une
  vtable ne la contredit ;
- **faible** : le graphe d'appels, un nom ou une vtable la contredit ;
- **inconnu** : deux preuves propres se contredisent.

## Le contrôle par échantillon

Graine `20261221`, `tools/classer_fonctions.py --echantillon 30` (et
`--echantillon 100 --groupe bully`). J'ai relu le pseudo-C de chaque fonction tirée.

| Groupe | Tirées | Erreurs | Ce qui le montre |
|---|---:|---:|---|
| jeu | 100 | 0 établie, 2 douteuses | liaisons, tracks et conditions, pools, caméras, chaînes du jeu ; douteuses : `00667890` (lit un tableau par un index 16 bits) et `00669ce0` (pose une chaîne à capacité fixe), qui pourraient être des inlines génériques |
| Gamebryo | 30 | 0 | lecture `NiStream` par la vtable en +18c, `NiRefObject`, rendu D3D10, dialogues Win32 de NiApplication ; 24 sur 30 ne tiennent qu'à la plage et à ce style |
| Lua | 30 | 0 | index −10000/−10001 de `lapi.c`, `luaB_assert` (« assertion failed! »), parcours du ramasse-miettes, `lundump.c`, `lzio.c` |
| runtime C | 30 | 0 | 23 nommées par Ghidra (« Visual Studio 2005 », dont l'aide du compilateur `00401240`), 7 funclets SEH et aides x87 du runtime |
| TinyXML | 30 | 5 de bibliothèque, 0 de catégorie | `0040bb00`, `0040bbab`, `0040bc50`, `0040bfb0`, `0040c8e0` sont des inlines de la STL (`std::string`, `std::vector`) appelés par TinyXML : source public dans les deux cas |
| funclets | 30 | 0 | 27 destructeurs de `NiFixedString` statiques (compteur en −8, chaîne vide `00951018`), 3 qui rendent une vtable ou un pointeur |
| sauts d'import | 30 | 0 | après correction (voir plus bas) |
| inconnu | 2 | — | `004121d0` (point × scalaire, recréée dans `src/` mais appelée par Gamebryo : inline probable de `NiPoint3`) ; `00824d30` (`return 0`, 3 octets, repliée par l'éditeur de liens dans 472 vtables et la liaison `StreamedScriptRemove`) |

Le premier tirage a trouvé une règle fausse : 4 des 41 « sauts d'import » sautaient par
des pointeurs de `.data`, pas par l'IAT. La règle vérifie maintenant la cible du saut,
et le tirage a été refait. Avant le tirage, trois autres règles avaient été corrigées
sur les contradictions du graphe : une fonction du jeu qui alloue un objet Gamebryo
(`0040a7d0`) n'est pas un inline ; les messages de la STL et de Gamebryo ne sont pas
des chaînes du jeu (`005b0050`, `00407870`).

**La marge** : 0 erreur établie et 2 douteuses sur 100 dans le jeu ; la borne haute à
95 % d'une proportion observée de 2 sur 100 est d'environ 7 %. D'où la fourchette de la
réponse.

## Les fonctions de Bully restantes, par taille

| Taille | Fonctions | Octets |
|---|---:|---:|
| ≤ 32 octets | 3 532 | 76 697 |
| 33 à 64 | 2 587 | 119 036 |
| 65 à 128 | 2 693 | 249 827 |
| 129 à 256 | 1 892 | 339 908 |
| au-delà | 2 295 | 1 886 618 |
| **Total** | **12 999** | **2 672 086** |

6 119 fonctions restantes (47 %) font 64 octets ou moins, mais 7 % des octets
restants ; les 2 295 de plus de 256 octets portent 71 % des octets.

## Où sont les petites fonctions : les sous-systèmes pour des séances de série

`tools/classer_fonctions.py --sous-systemes` rattache chaque fonction restante à
l'ancre la plus proche dans l'ordre des adresses : la classe racine du RTTI (méthode
ou vtable posée), une liaison Lua, ou le dossier de `src/` qui recrée une voisine.
Quand les ancres d'avant et d'après diffèrent, la ligne porte « ~ » : rattachement
approximatif.

| Sous-système | Restantes ≤ 64 octets | Leurs octets | Restantes en tout |
|---|---:|---:|---:|
| `Track` (les pistes de l'arbre d'actions, plus de 500 classes) | 1 582 | 49 564 | 2 186 |
| `Condition` (les conditions de l'arbre d'actions, plus de 400 classes) | 1 022 | 31 251 | 1 210 |
| Liaisons Lua | 290 (+ 54 ~) | 11 224 | 856 |
| ~ `src/core` (voisines du noyau déjà recréé) | 268 | 9 231 | 729 |
| `src/peds` et ~ `src/peds` | 297 | 10 405 | 885 |
| ~ `src/anim` | 149 | 5 553 | 566 |
| `HUDComponent` | 146 | 4 691 | 344 |
| `CPlaceable` (entités) et ~ | 181 | 5 611 | 385 |
| ~ `src/objects` et `src/objects` | 175 | 5 815 | 529 |
| `Minigame` | 78 | 2 529 | 418 |
| `FrontEndScreen` (menus) | 61 | 2 209 | 196 |
| ~ `IMDXactCommand` (son XACT du portage) | 59 | 1 865 | 162 |
| `CameraController` | 58 | 1 792 | 194 |

Les plus rentables pour des séances de série : **les tracks et les conditions de
l'arbre d'actions** (2 604 petites fonctions, des constructeurs, destructeurs et
méthodes de 10 à 60 octets, toutes nommées par le RTTI), **les liaisons Lua** (290
petites, nommées, et vérifiables par les scripts des missions), puis **le HUD** et
**les entités**.

## Les limites

- **Les inlines des en-têtes que seul le jeu appelle** restent comptés au jeu : rien ne
  les distingue d'une fonction du jeu quand ils ne posent pas de vtable. C'est la
  marge de 7 %.
- **Gamebryo tient surtout à la plage** (4 641 sur 5 139 en « probable ») : Gamebryo a
  été compilé sans le RTTI de Visual C++ (seulement 28 de ses classes en ont), et ses
  fonctions ne citent pas toutes une chaîne. Aucune fonction tirée n'avait l'air du jeu,
  et les deux qui appellent le jeu sans s'expliquer restent en « faible » : `00796e61`
  (slot de `ConditionLastWeapon`, à une adresse impaire : découpe de Ghidra douteuse) et
  `00839300` (nommée `GetClassID` par le dépôt).
- **Le portage PC de Mad Doc** (`BullyMain`, les classes `Md…`, l'émulation `Rw…`, le son
  XACT, l'entrée XInput) est compté au jeu : il est dans la plage du jeu et il faut le
  recréer comme le reste.
- **Les fonctions repliées** par l'éditeur de liens (`/OPT:ICF`, des corps identiques
  fusionnés) sont comptées une fois, dans la plage où il les a gardées.
- **Les funclets de fin** détruisent des objets statiques ; je n'ai pas cherché de quel
  fichier (jeu ou Gamebryo) vient chaque objet.
- **L'index lui-même** : seules les 20 819 fonctions que Ghidra a trouvées sont classées
  (une fonction comme `008dbf60`, absente de l'index, ne l'est pas).

## Refaire le classement

    python3 tools/classer_fonctions.py                    # écrit docs/classement-fonctions.tsv, imprime les comptes
    python3 tools/classer_fonctions.py --sous-systemes    # le tableau des sous-systèmes
    python3 tools/classer_fonctions.py --echantillon 30   # le contrôle (graine 20261221)

Une seconde sur la tour. Le script ne touche ni à `tools/avancement.py`, ni aux README :
le nouveau dénominateur est une proposition, à afficher ou non.
