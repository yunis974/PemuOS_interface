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
| `pemuos_interface` | `src/*.cpp` → `build/pemuos_interface` | Lié à `nrl`. `assets/` est copié à côté. |
| `nrl` | `external/NRL` → `build/nrl/libnrl.a` | `EXCLUDE_FROM_ALL` : on ne compile que ce dont le menu a besoin (pas l'exemple). Chemin surchargeable avec `-DNRL_DIR`. |
| `nds-frontend` | `external/nds_frontend` → `build/nds_frontend/nds-frontend` | Exécutable **séparé** pour l'instant. Usage : `nds-frontend <core.so> <rom>`. |

### Points connus / dette

- **nds_frontend utilise `${CMAKE_SOURCE_DIR}`** pour `src/` et `include/`. En sous-projet, cette variable désigne la racine de PemuOS : la cible se retrouve sans sources. Le `CMakeLists.txt` principal contourne ça (bloc `CONTOURNEMENT`) en ajoutant les sources quand la cible est vide. **Vrai correctif, à faire dans nds_frontend** : remplacer `CMAKE_SOURCE_DIR` par `CMAKE_CURRENT_SOURCE_DIR`. Le contournement deviendra alors inactif tout seul et pourra être supprimé.
- nds_frontend a des **chemins de sauvegarde codés en dur** (`/home/yunis/nds_frontend/savefiles/...` dans `src/frontend_core.c`), qui ne marchent ni chez les coéquipiers ni sur le Pi.
- nds_frontend télécharge `libretro-common` avec FetchContent au moment du configure, donc le premier `cmake` a besoin du réseau.

## 4. Journal

> Format : `### AAAA-MM-JJ — titre (auteur : humain / agent)` puis ce qui a été fait, pourquoi, et ce qui reste.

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
    