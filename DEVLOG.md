# DEVLOG — PemuOS_interface

Journal de bord du projet principal PemuOS, pour les humains **et** les agents IA.
**À lire avant de toucher au code. À compléter à chaque étape de travail** (une entrée datée en haut de la section 4).

Les sous-modules ont leurs propres journaux : `external/NRL/DEVLOG.md` pour NRL.
Ce fichier-ci ne note que ce qui concerne l'intégration et l'interface.

---

## 1. Vue d'ensemble

- **PemuOS** : console d'émulation (projet d'équipe) sur **Raspberry Pi Compute Module 5**, Linux minimal **Buildroot**, SDL3 en **KMSDRM** (sans X11 ni Wayland). Développement sur PC (Arch Linux).
- **PemuOS_interface** (ce dépôt, C++20, branche `master`) : le menu de la console, et le **projet principal** qui regroupe les autres dépôts en sous-modules git.
- **Sous-modules** (dépôts séparés, **jamais fusionnés**) :
  - `external/NRL` → `yunis974/NRL` (branche `main`) : bibliothèque de rendu C++20 (SDL3, SDL3_ttf, SDL3_image via pkg-config).
  - `external/nds_frontend` → `yunis974/nds_frontend` (branche `main`) : frontend libretro en C11, core melonDS chargé en `dlopen`. Les coéquipiers travaillent dessus dans leurs propres branches.
- Contrôles : manette ou clavier souris.

## 2. Règles

- **Attention modifier les repos `external/*` depuis ce dépôt**  modifie les depots originaux. Une modif dans un sous-module se commit et se pousse **dans le dépôt du sous-module**, puis on enregistre le nouveau commit ici (`git add external/X`).
- **Une seule SDL3**, celle du système. Le `CMakeLists.txt` principal fait `find_package(SDL3 CONFIG REQUIRED)` pour empêcher nds_frontend de télécharger sa propre SDL3.
- Un seul dossier de build (`build/`) pour tout ; `compile_commands.json` y est généré pour l'autocomplétion.

## 3. Architecture du build

| Élément | Où | Remarque |
|---|---|---|
| `pemuos_interface` | `src/*.cpp` + `src/*.c` → `build/pemuos_interface` | Lié à `nrl` et `nds_frontend`. `assets/` est copié à côté (les chemins d'images sont relatifs à l'exécutable). |
| `nrl` | `external/NRL` → `build/nrl/libnrl.a` | `EXCLUDE_FROM_ALL` : on ne compile que ce dont le menu a besoin (pas l'exemple). Chemin surchargeable avec `-DNRL_DIR`. |
| `nds-frontend` | `external/nds_frontend` → `build/nds_frontend/nds-frontend` | Exécutable **séparé** pour l'instant. Usage : `nds-frontend <core.so> <rom>`. |

### Points connus / dette

- **nds_frontend utilise `${CMAKE_SOURCE_DIR}`** pour `src/` et `include/`. En sous-projet, cette variable désigne la racine de PemuOS : la cible se retrouve sans sources. Le `CMakeLists.txt` principal contourne ça (bloc `CONTOURNEMENT`) en ajoutant les sources quand la cible est vide. **Vrai correctif, à faire dans nds_frontend** : remplacer `CMAKE_SOURCE_DIR` par `CMAKE_CURRENT_SOURCE_DIR`. Le contournement deviendra alors inactif tout seul et pourra être supprimé.
- nds_frontend a des **chemins de sauvegarde codés en dur** (`/home/yunis/nds_frontend/savefiles/...` dans `src/frontend_core.c`), qui ne marchent ni chez les coéquipiers ni sur le Pi.
- nds_frontend télécharge `libretro-common` avec FetchContent au moment du configure, donc le premier `cmake` a besoin du réseau.

## 4. Journal

> Format : `### AAAA-MM-JJ — titre (auteur : humain / agent)` puis ce qui a été fait, pourquoi, et ce qui reste.

### 2026-12-09 — Événements, ROMs dans le menu, manette en jeu, crash au changement de jeu (agent IA, à la demande de yunis974)

**Événements et menu** (dépôt PemuOS_interface)

| Fichier | Changement |
|---|---|
| `include/EventHandling.hpp`, `src/EventHandling.cpp` | **La seule boucle `SDL_PollEvent` du programme**, appelée à chaque image en menu comme en jeu. `enum class AppState { Menu, Game }` + `struct App`. Menu : croix/flèches = curseur, A/Entrée = lancer. Jeu : Home, Select+Start ou Échap = retour au menu (`frontend_game_stop`, donc partie sauvegardée puis fermée). `launch_game` lance la ROM de la case sélectionnée, rien sur une case vide. |
| `src/main.cpp` | Ne fait plus qu'init + boucle (événements, puis dessin selon l'état). Scanne les ROMs au démarrage (`PEMU_ROM_DIR`, voir `docs/ENV.md`). `frontend_game_shutdown()` à la fermeture (SRAM sauvegardée même si on quitte en jeu). |
| `src/controller.cpp`, `include/controller.hpp` | Un seul pointeur de manette. `Controller_handle_event` gère branchement/débranchement. |
| `src/menu.cpp`, `include/menu.hpp` | Curseur (`cursor.png`), `menu_on_button()`, `menu_init(rd, cartes)` remplit les cases, `menu_get_selected_game()` (nullptr = case vide). Chemins des images relatifs à l'exécutable (`ASSET(...)`) au lieu de `/home/yunis/...`. |

**ROMs** (lecture des `.nds`, code de RomFinder intégré)

| Fichier | Changement |
|---|---|
| `src/RomFinder.c`, `include/RomFinder.h` | Ajout de `lire_titre` (titre UTF-8 dans un buffer). Faute ligne 78 corrigée (`+` → `=`, cassait les accents). |
| `include/GameCard.hpp` | 3e champ `iconPath`. |
| `include/RomLibrary.hpp`, `src/RomLibrary.cpp` | `rom_lire()` → `std::optional<GameCard>`, icône écrite dans `build/cache/<rom>.bmp`. `RomLibrary_scan()` : sous-dossiers compris, tri par titre. |
| `CMakeLists.txt` | Compile aussi `src/*.c` (fait par yunis974). |

Détail et explications : `docs/GUIDE_ROMFINDER.md`.

**nds_frontend** (sous-module : ⚠️ **pas encore commité**, à commiter et pousser dans le dépôt `nds_frontend`, puis `git add external/nds_frontend` ici)

| Fichier | Changement |
|---|---|
| `src/frontend_input.c` | **Manette en jeu.** `s_padmap` : boutons par position (A = est, B = sud, X = nord, Y = ouest, L/R = gâchettes hautes, Start/Select), croix + stick gauche. Prend la manette déjà ouverte par le menu, sinon ouvre la première (marche aussi pour `nds-frontend` lancé seul). Recherchée à chaque image : branchement en jeu pris en compte. Le clavier marche toujours. |
| `src/frontend_core.c` | **Correctif du crash au changement de jeu.** melonDS DS plantait dans `retro_load_game` (`UpdateRenderer`) quand on chargeait un 2e jeu après `retro_unload_game`. `frontend_core_unload_game` fait maintenant `retro_deinit` + `retro_init` (nouvelle fonction `core_start`), comme RetroArch. |

**Vérifié**
- Compilation sans warning.
- Crash : reproduit sous gdb avec un programme de test (NSMB → Mario Kart), puis 5 changements de jeu d'affilée sans crash après correctif, SRAM relue à chaque relance.
- Lancement depuis un autre dossier : images chargées, 2 ROMs trouvées. `PEMU_ROM_DIR` vide → valeur par défaut ; dossier inexistant → message, menu vide, pas de crash.
- **Pas testé à la main** : navigation et boutons manette en jeu (pas d'appui physique possible pour l'agent).

**Reste à faire / à savoir**
- Select+Start pour revenir au menu est aussi envoyé au jeu pendant l'appui.
- Retour au menu = partie fermée (pas de pause/reprise).
- Icônes BMP : fond non transparent et floues à l'agrandissement (voir `docs/GUIDE_ROMFINDER.md`, section 8).
- `frontend_core.c` : `base_dir` (dossier système/sauvegarde du core, où melonDS DS crée `melonDS DS/`) = dossier courant au lancement. Sur la Pi, dépend du dossier où `S99startup` lance le programme.

### 2026-12-08 — Guide pour coder le menu (agent IA, à la demande de yunis974)

- Ajout de `docs/GUIDE_MENU.md` (+ capture `docs/maquette_menu.png`) pour un coéquipier qui vient du C : bases de C++, classes de NRL, git, commandes, plan pour sortir le menu de `main.cpp` (`MainMenu`, `GameTile`), mesures et plan d'étapes du menu d'après le Figma « Menu Pemu ».
- En parallèle, `Menu` est retiré de NRL (PR NRL #1) : la navigation se code ici. Après la fusion de cette PR, faire avancer le sous-module `external/NRL`.
- Suggestion du guide : passer la `Window` en 1080 × 720 (taille du Figma) pour recopier les coordonnées telles quelles.

### 2026-12-05 — Intégration NRL + nds_frontend en sous-modules (agent IA, à la demande de yunis974)

- Branche `integration-submodules` créée depuis `master`.
- Sous-modules ajoutés : `external/NRL` et `external/nds_frontend` (branche suivie : `main`).
- `CMakeLists.txt` :
  - passage à `LANGUAGES C CXX` ;
  - `NRL_DIR` = `external/NRL` par défaut ;
  - `add_subdirectory(external/nds_frontend)` ;
  - SDL3 système obligatoire ;
  - contournement `CMAKE_SOURCE_DIR` (voir section 3).
- Vérifié : les deux exécutables compilent sans warning, et `ldd` montre la même `/usr/lib/libSDL3.so.0` (3.4.16) pour les deux. `pemuos_interface` démarre (fenêtre et renderer créés).
- `.vscode/` configuré (CMake Tools, cpptools, clangd), plus `.clangd` à la racine. README : section « Cloner et compiler ».
- **Prochaine étape** : transformer nds_frontend en bibliothèque appelée par le menu. Avant ça, corriger `CMAKE_SOURCE_DIR` dans nds_frontend.

### 2026-12-05 — Synchronisation Son et video, les fps affichés sont mtn accurate et ya plus de prblm de framerates(normalement)

- `frontend_audio.h`:
  -ajout d'un getteur pour le SDL_AudioStream

- `frontend_game.c`:
  -ajout du calcul des fps réel
    