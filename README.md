# PemuOS_interface

Interface (menu) de **PemuOS**, une console d'émulation.
Ce dépôt est le projet principal : il inclut deux autres dépôts en **sous-modules git** :

| Dossier | Dépôt | Rôle |
|---|---|---|
| `external/NRL` | [yunis974/NRL](https://github.com/yunis974/NRL) | Bibliothèque de rendu C++20 (SDL3) utilisée par le menu |
| `external/nds_frontend` | [yunis974/nds_frontend](https://github.com/yunis974/nds_frontend) | Frontend libretro en C11 (core melonDS chargé en `dlopen`) |

Les dépôts ne sont **pas fusionnés** : chacun garde son historique, ses branches et ses PR.

Journal de bord du projet : [`DEVLOG.md`](DEVLOG.md).

Tu commences sur le menu (et tu viens du C) ? Lis [`docs/GUIDE_MENU.md`](docs/GUIDE_MENU.md) : bases de C++, utilisation de NRL, git, et plan du menu d'après la maquette Figma.

## Dépendances (Arch Linux)

```sh
sudo pacman -S cmake gcc pkgconf sdl3 sdl3_ttf sdl3_image
```

Une seule SDL3 est utilisée : celle du système. Le CMake échoue si elle est introuvable,
plutôt que de laisser nds_frontend télécharger sa propre copie.

## Cloner et compiler

```sh
git clone --recursive https://github.com/yunis974/PemuOS_interface.git
cd PemuOS_interface
```

Si le dépôt a déjà été cloné sans `--recursive` (dossiers `external/*` vides) :

```sh
git submodule update --init --recursive
```

Puis :

```sh
cmake -S . -B build
cmake --build build
```

Exécutables produits :

- `build/pemuos_interface` : le menu
- `build/nds_frontend/nds-frontend <core.so> <rom>` : le frontend NDS (séparé pour l'instant)

Pour utiliser une autre copie de NRL : `cmake -S . -B build -DNRL_DIR=/chemin/vers/NRL`.

## Travailler avec les sous-modules

```sh
# Après un git pull du projet principal : remettre les sous-modules au commit enregistré
git submodule update --init --recursive

# Faire avancer un sous-module au dernier commit de sa branche distante
git submodule update --remote external/NRL
git add external/NRL && git commit -m "Bump NRL"

# Modifier un sous-module
cd external/NRL
git switch main            # un sous-module est souvent en "detached HEAD" : se mettre sur une branche
# ... modifs ...
git commit -am "..." && git push
cd ../..
git add external/NRL && git commit -m "Bump NRL"   # enregistre le nouveau commit dans PemuOS
```

## VS Code

Ouvrir le dossier `PemuOS_interface` : CMake Tools configure le projet dans `build/`,
et l'autocomplétion (cpptools ou clangd) lit `build/compile_commands.json`.
Si vous installez clangd, désactivez l'IntelliSense de cpptools (clangd le propose) pour éviter les doublons.
