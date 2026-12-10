# Variables d'environnement de PemuOS

Les chemins qui changent entre le PC de dev et la Pi (ROMs, sauvegardes…) passent
par des **variables d'environnement** plutôt que d'être codés en dur.
Le même binaire marche alors partout : sur la Pi les variables sont définies par
l'OS, sur le PC on les définit à la main (ou on laisse la valeur par défaut).

---

## Liste des variables

| Variable | Valeur sur la Pi | Lue par | Si absente |
|---|---|---|---|
| `PEMU_ROM_DIR` | `/roms` | le menu (`src/main.cpp`, ✅ branché) | `DEFAULT_ROM_DIR` dans `main.cpp` (dossier de dev de yunis974) |
| `PEMU_SAVE_DIR` | *(pas définie)* | `nds_frontend` (`frontend_game.c`) | la sauvegarde `.sav` est écrite **à côté de la ROM** |
| `SDL_VIDEO_DRIVER` | `kmsdrm` | SDL3 | SDL choisit seul (X11/Wayland sur PC) |
| `SDL_AUDIO_DRIVER` | `alsa` | SDL3 | SDL choisit seul (PipeWire/Pulse sur PC) |
| `PEMUOS_DIR` | *(pas définie)* | `startup_launch.sh` (OS) | le script cherche le binaire tout seul |

Sur la Pi, `PEMU_SAVE_DIR` n'est pas définie : les sauvegardes vont donc dans
`/roms/<nom du jeu>.sav`.

---

## Où elles sont définies (côté OS, repo `build-cm5`)

Il y a **deux endroits**, et une variable utile à PemuOS doit être dans les deux :

| Fichier (dans `board/pemuos/overlay/`) | Sert à | Pourquoi |
|---|---|---|
| `etc/init.d/S99startup` | PemuOS lancé **au boot** | le script de démarrage n'a pas l'environnement d'un shell de connexion |
| `etc/profile.d/pemuos.sh` | les shells (SSH, console) | pour lancer/tester PemuOS à la main avec les mêmes valeurs |

`etc/profile.d/sdl.sh` contient les deux variables SDL pour les shells.

### Ajouter une variable

1. Dans `build-cm5`, ajouter `export MA_VAR=valeur` dans **`S99startup`**
   (à côté des autres `export`, avant `start-stop-daemon`) **et** dans
   **`etc/profile.d/pemuos.sh`**.
2. La lire dans le code (voir ci-dessous) avec une valeur par défaut.
3. L'ajouter au tableau de ce fichier.

### Vérifier sur la Pi

```sh
# valeurs vues par PemuOS en train de tourner
tr '\0' '\n' < /proc/$(pidof pemuos_interface)/environ | grep -E 'PEMU|SDL'

# valeurs dans un shell SSH
env | grep PEMU
```

---

## Les lire dans le code

**Règle : toujours prévoir une valeur par défaut**, sinon le programme casse sur
le PC où la variable n'existe pas. `getenv` renvoie `nullptr` (ou `NULL`) si la
variable n'existe pas.

### En C++ (menu, `src/*.cpp`)

```cpp
#include <cstdlib>
#include <string>

// Renvoie la variable, ou `defaut` si elle est absente ou vide
static std::string env_or(const char *nom, const char *defaut)
{
    const char *v = std::getenv(nom);
    return (v && v[0]) ? v : defaut;
}

std::string rom_dir = env_or("PEMU_ROM_DIR", "roms");
```

### En C (`nds_frontend`, `src/RomFinder.c`)

C'est la même idée, c'est d'ailleurs ce que fait déjà `frontend_game.c` :

```c
#include <stdlib.h>

const char *save_dir = getenv("PEMU_SAVE_DIR");
if (save_dir && save_dir[0]) {
    /* utiliser save_dir */
} else {
    /* valeur par défaut */
}
```

On peut aussi utiliser `SDL_getenv()`, qui fait la même chose.

### Ce qui est branché dans le code

| Variable | Où | Comment |
|---|---|---|
| `PEMU_ROM_DIR` | `src/main.cpp` | `env_or("PEMU_ROM_DIR", DEFAULT_ROM_DIR)` puis `RomLibrary_scan()` (`src/RomLibrary.cpp`). Sous-dossiers compris (`/roms/Jeu/jeu.nds` marche), `.nds` seulement, triés par titre. Dossier absent → message `[ROMS]Impossible d'ouvrir…` et menu vide, pas de crash. |
| `PEMU_SAVE_DIR` | `external/nds_frontend/src/frontend_game.c` | Déjà branché : `<PEMU_SAVE_DIR>/<rom>.sav`, sinon à côté de la ROM. |

Les **images du menu** et le **core** ne passent pas par une variable : ils sont cherchés à côté de l'exécutable (`SDL_GetBasePath()`), où CMake copie `assets/`. Pareil pour les icônes extraites des ROMs (`build/cache/`).

### Exemple (version de départ) : lister les ROMs de `PEMU_ROM_DIR`

La version réellement utilisée est `RomLibrary_scan()` dans `src/RomLibrary.cpp`.

Pour remplacer le `ROM_PATH` codé en dur dans `main.cpp` :

```cpp
#include <algorithm>
#include <filesystem>
#include <vector>
namespace fs = std::filesystem;

std::vector<fs::path> lister_roms()
{
    fs::path dir = env_or("PEMU_ROM_DIR", "roms");
    std::vector<fs::path> roms;

    std::error_code ec;   // pas d'exception si le dossier n'existe pas
    for (const auto &e : fs::directory_iterator(dir, ec)) {
        if (e.is_regular_file() && e.path().extension() == ".nds")
            roms.push_back(e.path());
    }
    std::sort(roms.begin(), roms.end());
    return roms;
}
```

Chaque chemin peut ensuite être donné à `lire_banniere()` (`RomFinder`) pour
récupérer le titre et l'icône, puis à `frontend_game_start()` pour lancer le jeu.

---

## Tester sur le PC

Sans rien définir, ce sont les valeurs par défaut qui sont utilisées. Pour simuler
la Pi :

```sh
cd build
PEMU_ROM_DIR=~/roms PEMU_SAVE_DIR=~/saves ./pemuos_interface
```

Ou pour toute la session du terminal :

```sh
export PEMU_ROM_DIR=~/roms
export PEMU_SAVE_DIR=~/saves
./pemuos_interface
```

Ne pas définir `SDL_VIDEO_DRIVER=kmsdrm` sur le PC : ça ne marche que sans
bureau (X11/Wayland), comme sur la Pi.

---

## Ajouter des ROMs sur la Pi

- **Dans l'image** : déposer les fichiers dans `build-cm5/board/pemuos/overlay/roms/`
  puis rebuild. Attention : ne pas commit de ROMs sur GitHub.
- **Sans rebuild** : `scp jeu.nds root@pemu.home:/roms/`
