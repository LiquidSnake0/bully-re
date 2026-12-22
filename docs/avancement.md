# Avancement

Combien des fonctions de `bully.exe` le dépôt a recréées. Généré par
`tools/avancement.py` (mis à jour à chaque commit) ; méthode dans l'en-tête du script.

## Sur le code du jeu

Le code propre à Bully (jeu et portage PC), sans le moteur Gamebryo, Lua, TinyXML ni le
runtime C, qui ne se recréent pas à la main : le tri est dans [classement.md](classement.md).

| | Fonctions | % du nombre | Octets de code | % du code |
|---|---:|---:|---:|---:|
| **Recréées** (citées dans `src/`) | 1 465 | 10,1 % | 430 370 | **13,9 %** |
| Comprises (code, docs, outils, noms) | 2 363 | 16,3 % | 634 220 | 20,4 % |
| Total du code du jeu | 14 463 | 100 % | 3 102 418 | 100 % |

## Sur l'exe entier

| | Fonctions | % du nombre | Octets de code | % du code |
|---|---:|---:|---:|---:|
| **Recréées** (citées dans `src/`) | 1 480 | 7,1 % | 430 938 | **9,6 %** |
| Comprises (code, docs, outils, noms) | 2 396 | 11,5 % | 636 732 | 14,2 % |
| Total de l'exe | 20 819 | 100 % | 4 480 993 | 100 % |

## Par sous-système (fonctions citées dans `src/`)

| Dossier | Fonctions | Octets |
|---|---:|---:|
| `src/peds` | 635 | 159 552 |
| `src/core` | 470 | 139 627 |
| `src/objects` | 241 | 85 178 |
| `src/collision` | 72 | 37 146 |
| `src/anim` | 96 | 30 270 |
| `src/entities` | 98 | 28 520 |
| `src/hud` | 67 | 15 569 |
| `src/vehicles` | 46 | 12 299 |
| `src/cutscene` | 4 | 8 383 |
| `src/audio` | 18 | 5 905 |
| `src/render` | 13 | 2 990 |
| `src/gamebryo` | 1 | 230 |
| `src/common.h` | 1 | 174 |

Relevé du 22.12.2026.
