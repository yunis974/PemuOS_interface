# Brancher RomFinder (lecture des .nds) dans PemuOS_interface

Guide pour intégrer `include/RomFinder.h` et `src/RomFinder.c` (lecture de la bannière d'une ROM DS : titre + icône) au menu C++.

**Idée générale** : chaque case du menu contient soit une `GameCard` (un jeu), soit rien (case vide). Au démarrage, on parcourt le dossier des ROMs, on lit chaque `.nds` avec le code C de RomFinder, et on remplit les cases. Quand on appuie sur A, on regarde si la case a un jeu : si oui, on lance son chemin.

```
dossier de ROMs ──> rom_lire() (C++) ──> lire_banniere / lire_titre / ecrire_icone (C)
                         │
                         └──> std::optional<GameCard> ──> case du menu (ImageIcon)
                                                              │
                                     appui sur A ──> game ? lancer getGamePath()
```

---

## Où on en est (9 décembre 2026) : tout est branché ✅

| Étape | Section | Fichier |
|---|---|---|
| CMake compile les `.c`, include et `main` de `RomFinder.c` corrigés | 1 | `CMakeLists.txt`, `src/RomFinder.c` |
| `lire_titre` (faute `+`/`=` de la ligne 78 corrigée) | 3 | `src/RomFinder.c`, `include/RomFinder.h` |
| `iconPath` dans `GameCard` | 4 | `include/GameCard.hpp` |
| `rom_lire` + `RomLibrary_scan` | 5 | `include/RomLibrary.hpp`, `src/RomLibrary.cpp` |
| `std::optional<GameCard>` dans `ImageIcon`, cases remplies dans `menu_init(rd, cartes)` | 6 | `src/menu.cpp`, `include/menu.hpp` |
| `menu_get_selected_game()` + `launch_game` sans `ROM_PATH` | 7 | `src/menu.cpp`, `src/EventHandling.cpp` |
| Scan au démarrage | 7 | `src/main.cpp` |

### Différences avec le code des sections ci-dessous

- **Sous-dossiers** : `RomLibrary_scan` utilise `recursive_directory_iterator`, parce que les ROMs sont rangées une par dossier (`rom/Mario Kart DS (...)/jeu.nds`).
- **Tri** : les jeux sont triés par titre, sinon l'ordre change selon le disque.
- **Icônes** : écrites dans `build/cache/` (à côté de l'exécutable, via `SDL_GetBasePath()`), pas dans `cache/` relatif au dossier courant.
- **Titre** : `rom_lire` garde seulement la première ligne. Si la bannière n'a pas de titre, on prend le nom du fichier.
- **Dossier par défaut** : `DEFAULT_ROM_DIR` dans `main.cpp` (`/home/yunis/DATA TRANSFER/RomsEtTruc/rom`), remplaçable par `PEMU_ROM_DIR`.

Testé : 2 jeux trouvés (New Super Mario Bros., Mario Kart DS), icônes BMP correctes dans `build/cache/`.

Les sections ci-dessous gardent tout le détail, y compris pour ce qui est déjà fait.

---

## 1. Les trois problèmes qui bloquent la compilation ✅

1. **Le fichier n'est pas compilé.** Le `CMakeLists.txt` ne prend que les `.cpp` :
   ```cmake
   file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.cpp")
   ```
   Ajouter les `.c` sur la même ligne :
   ```cmake
   file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/src/*.cpp"
        "${PROJECT_SOURCE_DIR}/src/*.c")
   ```
   Le projet est déjà en `LANGUAGES C CXX`, donc le C passe sans rien d'autre.

2. **Le nom de l'include est faux.** `RomFinder.c` fait `#include "nds.h"`, mais le header s'appelle `RomFinder.h`.

3. **Il y a deux `main()`.** `RomFinder.c` a son propre `main` (c'était un petit programme de test), qui entre en conflit avec `main.cpp` : l'éditeur de liens refuse avec une erreur « multiple definition of main ». Le supprimer, ou l'entourer pour garder l'outil de test :
   ```c
   #ifdef ROMFINDER_STANDALONE
   int main(int argc, char **argv) { ... }
   #endif
   ```

Bonne nouvelle : le header a déjà son `extern "C"`. On peut donc faire `#include "RomFinder.h"` directement depuis le C++.

---

## 2. Ce que sort le code de RomFinder

| Fonction | Ce qu'elle fait | Ce qu'on en récupère |
|---|---|---|
| `lire_banniere(chemin, b)` | lit les 0x840 octets de la bannière dans `b` | 1 si OK, 0 sinon |
| `afficher_titre(b)` | **affiche** le titre dans le terminal | rien (inutilisable pour le menu) |
| `ecrire_icone(chemin, b)` | **écrit un fichier** `.bmp` 32×32 sur le disque | 1 si OK, 0 sinon |

Donc :

- **Le titre** est une chaîne (un tableau `char[]`), pas un seul `char`. Mais `afficher_titre` ne le donne pas : il faut une fonction `lire_titre` (section 3).
- **Le `.bmp`** est un fichier sur le disque. On ne le manipule pas dans le code : ce qui compte, c'est son **chemin**, qu'on donne ensuite à `Image::Load()`.

---

## 3. Créer `lire_titre` ⚠️ (faute ligne 78, voir plus haut)

`afficher_titre` fait des `putchar`. Pour le menu, il faut le titre dans une chaîne. C'est la même boucle UTF-16 → UTF-8, sauf qu'on écrit dans un tableau au lieu du terminal.

### Dans `RomFinder.c`, juste sous `afficher_titre`

```c
void lire_titre(const uint8_t b[TAILLE_BANNIERE], char *out, size_t taille)
{
    size_t n = 0;

    /* Titre français (0x440) : UTF-16 vers UTF-8, comme afficher_titre */
    for (int i = 0x440; i < 0x540; i += 2) {
        int c = b[i] | b[i + 1] << 8;
        if (!c) break;

        if (c < 0x80) {
            if (n + 1 >= taille) break;          /* plus de place */
            out[n++] = (char)c;
        } else if (c < 0x800) {
            if (n + 2 >= taille) break;
            out[n++] = (char)(0xC0 | c >> 6);
            out[n++] = (char)(0x80 | (c & 63));
        } else {
            if (n + 3 >= taille) break;
            out[n++] = (char)(0xE0 | c >> 12);
            out[n++] = (char)(0x80 | (c >> 6 & 63));
            out[n++] = (char)(0x80 | (c & 63));
        }
    }
    out[n] = '\0';                               /* fin de chaîne */
}
```

### Dans `RomFinder.h`, dans le bloc `extern "C"`

```c
#include <stddef.h>   /* pour size_t, en haut avec les autres includes */

/* Écrit le titre français en UTF-8 dans out (taille = taille du tableau). */
void lire_titre(const uint8_t b[TAILLE_BANNIERE], char *out, size_t taille);
```

### Ce qui change par rapport à `afficher_titre`

- `n` compte combien d'octets on a déjà écrits dans `out`.
- Avant chaque écriture, on vérifie qu'il reste de la place (`n + x >= taille`), sinon on sortirait du tableau. On garde toujours une case pour le `'\0'`.
- Le `'\0'` final fait de `out` une vraie chaîne C. C'est lui qui permet ensuite `std::string titre = buf;` en C++.

### Test rapide dans `main.cpp`

```cpp
uint8_t b[TAILLE_BANNIERE];
if (lire_banniere("/chemin/vers/jeu.nds", b)) {
    char titre[256];
    lire_titre(b, titre, sizeof titre);
    SDL_Log("Titre : %s", titre);
}
```

On devrait voir quelque chose comme `New Super Mario Bros.` suivi du nom de l'éditeur. Le titre DS contient plusieurs lignes séparées par `\n` (titre, sous-titre, éditeur), c'est normal. Pour l'affichage, couper au premier `\n`.

---

## 4. Ajouter le chemin de l'icône à `GameCard` ⬜

`GameCard` contient déjà le nom et le chemin du jeu. On ajoute le chemin du `.bmp` :

```cpp
#pragma once

#include <string>

class GameCard
{
public:
    GameCard(std::string gameName, std::string gamePath, std::string iconPath)
    {
        g_name = gameName;
        g_path = gamePath;
        g_icon = iconPath;
    }

    const std::string& getGameName() const { return g_name; }
    const std::string& getGamePath() const { return g_path; }
    const std::string& getIconPath() const { return g_icon; }   // "" = pas d'icône

private:
    std::string g_name;
    std::string g_path;
    std::string g_icon;
};
```

---

## 5. La fonction qui lit une ROM : `rom_lire` ⬜

### Entrées et sorties

| | Quoi | Type |
|---|---|---|
| **Entrée** | chemin de la ROM (`/roms/mario.nds`) | chaîne |
| **Sortie** | titre du jeu | chaîne |
| **Sortie** | chemin du `.bmp` créé (`cache/mario.bmp`) | chaîne |
| **Sortie** | ça a marché ou pas (fichier pas une vraie ROM…) | booléen |

Toutes les sorties tiennent dans une `GameCard`, et « ça n'a pas marché » se dit avec un `std::optional` vide. La fonction renvoie donc un `std::optional<GameCard>`.

On la fait **en C++** : le code de bas niveau de ton pote (lire les octets) reste en C, et l'assemblage se fait en C++, sans jongler avec les buffers.

### `include/RomLibrary.hpp`

```cpp
#pragma once

#include <optional>
#include <string>
#include <vector>
#include "GameCard.hpp"

// Lit la ROM, écrit son icône dans cache/, et renvoie la carte du jeu.
// Renvoie std::nullopt si ce n'est pas une ROM lisible.
std::optional<GameCard> rom_lire(const std::string &rom_path);

// Lit toutes les .nds d'un dossier.
std::vector<GameCard> RomLibrary_scan(const std::string &dossier);
```

### `src/RomLibrary.cpp`

```cpp
#include "RomLibrary.hpp"
#include "RomFinder.h"
#include <filesystem>

std::optional<GameCard> rom_lire(const std::string &rom_path)
{
    uint8_t b[TAILLE_BANNIERE];
    if (!lire_banniere(rom_path.c_str(), b))
        return std::nullopt;                       // pas une ROM : pas de carte

    char titre[256];
    lire_titre(b, titre, sizeof titre);

    std::filesystem::create_directories("cache");
    std::string icone = "cache/" + std::filesystem::path(rom_path).stem().string() + ".bmp";
    if (!ecrire_icone(icone.c_str(), b))
        icone = "";                                // pas d'icône, on garde EmptySlot

    return GameCard(titre, rom_path, icone);
}

std::vector<GameCard> RomLibrary_scan(const std::string &dossier)
{
    std::vector<GameCard> cartes;

    for (auto &f : std::filesystem::directory_iterator(dossier)) {
        if (f.path().extension() != ".nds")
            continue;
        if (auto carte = rom_lire(f.path().string()))
            cartes.push_back(*carte);
    }
    return cartes;
}
```

### Variante en C pur (pour info)

En C, on ne peut pas renvoyer plusieurs chaînes : on passe des tableaux que la fonction remplit (paramètres de sortie) et on renvoie 1 ou 0.

```c
/* Retourne 1 si réussi, 0 sinon. Remplit titre et écrit l'icône dans chemin_icone. */
int rom_lire_infos(const char *chemin_rom,      /* entrée */
                   const char *chemin_icone,    /* entrée : où écrire le .bmp */
                   char *titre, size_t taille); /* sortie : rempli par la fonction */
```

Ça marche, mais la version C++ s'emboîte mieux avec le menu.

---

## 6. Mettre une `GameCard` dans chaque case du menu (moitié faite)

### Pourquoi `GameCard game;` ne compile pas

Le seul constructeur de `GameCard` prend des arguments. Avec `GameCard game;` dans `ImageIcon`, C++ doit construire `game` sans argument, donc il cherche `GameCard()`, qui n'existe pas. D'où l'erreur « no matching function for call to `GameCard::GameCard()` ».

Et de toute façon, **un objet ne peut pas être `nullptr`** : seul un pointeur peut l'être. Pour « case vide ou case avec un jeu », il faut `std::optional`.

### `ImageIcon` avec `std::optional<GameCard>` ✅

`std::optional<GameCard>` veut dire « soit une `GameCard`, soit rien ». Par défaut il est vide, donc pas besoin de constructeur sans argument.

```cpp
#include <optional>
#include "GameCard.hpp"

class ImageIcon : public Image
{
public:
    ImageIcon(SDL_Renderer * rd, const std::string& path, float x, float y)
    : Image(rd, path,
            Transform{ .position{x, y}, .scale{ICON_SIZE, ICON_SIZE} },
            Style{ .color{255, 255, 255}, .opacity{1.f}, .visible{true} })
    {}

    std::optional<GameCard> game;   // vide par défaut = case vide
};
```

### Remplir les cases après le scan ⬜

Dans `menu_init` (par exemple `menu_init(rd, cartes)`), après `create_grid` :

```cpp
for (size_t i = 0; i < cartes.size() && i < icon_vec.size(); i++) {
    icon_vec[i]->game = cartes[i];
    if (!cartes[i].getIconPath().empty())
        icon_vec[i]->Load(cartes[i].getIconPath());   // remplace l'image EmptySlot
}
```

Les cases en trop restent vides (`game` vide, image `EmptySlot`).

### S'en servir comme d'un pointeur

| Avec un pointeur | Avec `std::optional` |
|---|---|
| `if (game != nullptr)` | `if (game)` |
| `game->getGamePath()` | `game->getGamePath()` |
| `game = nullptr;` | `game.reset();` |

### Les autres façons de faire, et pourquoi je ne les prendrais pas

- **Un pointeur `GameCard *game = nullptr;`** : la `GameCard` doit alors vivre ailleurs (dans le `std::vector` du scan). Si ce vector grossit après coup, il déplace ses éléments en mémoire et les pointeurs pointent dans le vide. Faisable, mais piégeux.
- **Un constructeur vide dans `GameCard`** et tester `getGamePath().empty()` : ça marche, mais « case vide » devient une convention cachée au lieu d'être visible dans le type.

---

## 7. Lancer le bon jeu dans `EventHandling.cpp` ⬜

Il faut un moyen d'accéder à la case sélectionnée depuis `EventHandling.cpp`. Par exemple, dans `menu.hpp` :

```cpp
// Le jeu de la case sélectionnée, ou nullptr si la case est vide
const GameCard *menu_get_selected_game();
```

```cpp
// menu.cpp
const GameCard *menu_get_selected_game()
{
    auto &ic = icon_vec[selected];
    return ic->game ? &*ic->game : nullptr;
}
```

Ici le pointeur ne pose pas de problème : il est utilisé tout de suite pour lancer le jeu, pas gardé.

Puis `launch_game` utilise ce jeu au lieu du `ROM_PATH` codé en dur :

```cpp
static void launch_game(App &app)
{
    const GameCard *jeu = menu_get_selected_game();
    if (!jeu)
        return;                                    // case vide : on ne fait rien

    std::string core = std::string(SDL_GetBasePath()) + CORE;
    if (frontend_game_start(app.renderer, core.c_str(), jeu->getGamePath().c_str()))
        app.state = AppState::Game;
    else
        SDL_Log("[EVENT]Impossible de lancer %s", jeu->getGameName().c_str());
}
```

Le test de case vide est important : sans lui, appuyer sur A sur une case vide ferait planter le programme.

### Dossier des ROMs

Le chemin peut venir d'une variable d'environnement (`PEMU_ROM_DIR`), comme le fait déjà le frontend avec `PEMU_SAVE_DIR`. C'est pratique pour le Pi :

```cpp
const char *dir = getenv("PEMU_ROM_DIR");
auto cartes = RomLibrary_scan(dir ? dir : "/home/yunis/roms");
```

---

## 8. Limites des icônes BMP (pour plus tard)

- **Fond coloré** : le BMP n'a pas de transparence. Sur DS, la couleur 0 de la palette est transparente, donc les icônes auront un fond coloré. La solution propre : fabriquer une `SDL_Surface` RGBA en mémoire (sans fichier). Ça demande d'ajouter à NRL un `Image` qui accepte une texture.
- **Icône floue** : l'icône fait 32×32 et s'affiche en 130×130. Le correctif est `SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST)`, mais NRL ne donne pas accès à la texture : là aussi, il faudra un petit ajout dans NRL.
- **Défilement** : mettre le jeu dans l'icône (l'objet qui dessine) marche très bien avec 15 cases. Avec plus de jeux et plusieurs pages, il vaudra mieux garder la liste des jeux à part, la case `i` affichant le jeu `page * 15 + i`.

---

## 9. Ordre pour avancer sans tout casser

1. ~~Corriger le CMake, l'include et le `main` de `RomFinder.c` (section 1), puis compiler.~~ ✅
2. ~~Ajouter `lire_titre` (section 3).~~ ✅ Reste : corriger la faute de la ligne 78, puis tester avec le `SDL_Log` de la section 3 (sur une ROM dont le titre a un accent, si possible).
3. ~~Ajouter `std::optional<GameCard>` dans `ImageIcon`.~~ ✅
4. Ajouter `iconPath` à `GameCard` (section 4), puis `rom_lire` et `RomLibrary_scan` (section 5). Afficher les titres trouvés dans la console.
5. Remplir les cases avec les cartes dans `menu_init` (section 6).
6. Brancher le lancement sur la case sélectionnée (section 7).
