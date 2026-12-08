# Guide : coder le menu de PemuOS (pour qui vient du C)

Ce guide est pour toi si tu connais le C mais pas (ou peu) le C++, et que tu vas coder
le menu de la console d'après la maquette Figma. Il explique :

1. [Le C++ dont tu as besoin, vu depuis le C](#1-le-c-dont-tu-as-besoin-vu-depuis-le-c)
2. [Comment utiliser NRL (Window, Rect, Text, Image…)](#2-utiliser-nrl)
3. [Git au quotidien (pull, branche, commit, push, conflits)](#3-git-au-quotidien)
4. [Commandes utiles (build, lancer, déboguer)](#4-commandes-utiles)
5. [Démêler `main.cpp` : sortir le menu dans ses propres fichiers](#5-démêler-maincpp)
6. [Plan de réalisation du menu d'après le Figma](#6-plan-de-réalisation-du-menu)
7. [Checklist avant d'ouvrir une PR](#7-checklist-avant-une-pr)

Le guide donne des **explications et des petits morceaux de code**, pas le menu tout fait :
le but est que tu l'écrives et que tu le comprennes.

À lire aussi : [`README.md`](../README.md) (compiler, sous-modules) et [`DEVLOG.md`](../DEVLOG.md)
(journal du projet). Les vrais en-têtes de NRL sont dans `external/NRL/include/` : en cas de doute,
c'est eux qui ont raison, pas ce guide.

---

## 1. Le C++ dont tu as besoin, vu depuis le C

On reste sur du C++ **simple** (règle du projet) : classes, héritage, `std::string`, `std::vector`,
`std::unique_ptr`, lambdas. Pas de templates à écrire toi-même.

### 1.1 Une classe = une struct + ses fonctions

En C tu écrirais :

```c
struct Counter { int value; };
void counter_init(struct Counter *c) { c->value = 0; }
void counter_add(struct Counter *c, int n) { c->value += n; }
```

En C++ les fonctions vont **dans** la classe, et `this` remplace le paramètre `c` (implicite) :

```cpp
class Counter
{
public:
    Counter() { value = 0; }        // constructeur : remplace counter_init, appelé tout seul
    void Add(int n) { value += n; } // méthode : "value" = this->value
    int Get() const { return value; } // const : la méthode ne modifie pas l'objet

private:
    int value;                      // private : accessible seulement par les méthodes
};

Counter c;      // le constructeur est appelé ici
c.Add(3);       // en C : counter_add(&c, 3)
```

- `public:` / `private:` : ce qui est utilisable depuis l'extérieur ou non.
- Le **destructeur** `~Counter()` est appelé automatiquement quand l'objet sort de sa portée
  (fin du bloc `{ }`) ou quand on le `delete`. C'est là qu'on libère les ressources
  (`SDL_DestroyTexture`, `TTF_CloseFont`…). C'est ce qu'on appelle le **RAII** : plus besoin
  de penser au `free`.

### 1.2 Fichiers : `.hpp` + `.cpp`

Comme en C avec `.h` / `.c` :

```cpp
// include/GameTile.hpp : la déclaration
#pragma once            // remplace les #ifndef / #define / #endif
class GameTile { public: void SetSelected(bool s); private: bool selected = false; };

// src/GameTile.cpp : la définition, avec "NomDeClasse::" devant
#include "GameTile.hpp"
void GameTile::SetSelected(bool s) { selected = s; }
```

### 1.3 Héritage et `override`

Tous les éléments de NRL héritent de `Node`. Pour créer ton propre élément, tu hérites aussi :

```cpp
class GameTile : public Node    // GameTile "est un" Node : il a transform, style, AddChild...
{
public:
    void Draw() override;       // remplace la version de Node (virtual) ; override = le compilateur vérifie
};
```

`virtual` en C, ce serait un pointeur de fonction dans la struct : quand NRL appelle `node->Draw()`,
c'est la version de la vraie classe (`Rect`, `Text`, `GameTile`…) qui s'exécute.

### 1.4 Références (`&`)

Une référence, c'est un pointeur qui ne peut pas être `NULL` et qu'on utilise sans `*` ni `->` :

```cpp
void Rename(std::string& name) { name = "Zelda"; }   // modifie la variable de l'appelant
void Print(const std::string& name) { /* ... */ }    // const & : pas de copie, pas de modif
```

Règle simple : pour passer une `std::string` ou un `std::vector` à une fonction, prends
`const std::string&` (lecture) ou `std::string&` (modification). Par valeur = copie.

### 1.5 `std::string` et `std::vector`

Fini les `char[256]`, `strcpy` et `malloc` :

```cpp
#include <string>
#include <vector>

std::string path = "/roms/" + fileName;       // concaténation avec +
if (path.ends_with(".nds")) { }               // C++20
SDL_Log("%s", path.c_str());                  // c_str() pour les fonctions C (SDL, libretro)

std::vector<int> v;      // tableau dynamique
v.push_back(4);          // ajoute à la fin (la mémoire grandit toute seule)
v.size();                // nombre d'éléments
for (int x : v) { }      // boucle sur tous les éléments
for (size_t i = 0; i < v.size(); i++) { v[i]; }   // ou à l'ancienne
```

### 1.6 `std::unique_ptr` : le `malloc` qui se libère tout seul

NRL l'utilise pour les enfants d'un node. Un `unique_ptr` **possède** l'objet et le détruit
quand il disparaît. Il ne peut pas être copié, seulement **déplacé** avec `std::move` :

```cpp
#include <memory>

std::unique_ptr<Rect> r = std::make_unique<Rect>(renderer, Transform{}, Style{});  // ~ malloc + constructeur
Rect* raw = r.get();             // pointeur "normal" pour l'utiliser plus tard
parent.AddChild(std::move(r));   // on DONNE l'objet au parent ; r est vide après ça
raw->radius = 24.f;              // OK : l'objet existe toujours, c'est le parent qui le possède
```

Retiens : `make_unique` pour créer, `std::move` pour donner, et un pointeur brut (`Rect*`) pour
garder un accès. Pas de `delete` à écrire.

### 1.7 Lambdas et `std::function`

`Button::onPress` est un `std::function<void()>` : « n'importe quoi qu'on peut appeler sans argument ».
Une **lambda** est une petite fonction écrite sur place. Les crochets disent quelles variables
elle peut utiliser :

```cpp
button.onPress = [&]() { StartGame(window.GetRenderer()); };  // [&] : accès aux variables autour
```

C'est exactement pour ça que la ligne `launchGame.onPress = btnTest;` est commentée dans
`main.cpp` : `btnTest` prend un `SDL_Renderer*`, alors que `onPress` n'en prend aucun.
La lambda ci-dessus règle le problème.

Attention : avec `[&]`, les variables doivent encore exister quand la lambda est appelée.

### 1.8 `enum class`

```cpp
enum class AppState { Menu, Game };
AppState state = AppState::Menu;     // il faut écrire AppState:: devant
```

Comme un `enum` C, mais les noms ne polluent pas tout le fichier.

### 1.9 Appeler du C depuis le C++

`nds_frontend` est en C. Son en-tête `frontend_game.h` contient déjà `extern "C"`, donc tu
l'inclus et tu appelles ses fonctions normalement depuis le C++.

---

## 2. Utiliser NRL

NRL (`external/NRL`) dessine un **arbre de nodes**. Chaque node a :

- `transform.position` : position **relative à son parent** (en pixels) ;
- `transform.scale` : taille en pixels ;
- `style.color` (r, g, b, a), `style.opacity` (0 à 1, multipliée par celle des parents),
  `style.visible` (invisible = ses enfants ne sont pas dessinés non plus).

`Render()` dessine le node, puis ses enfants par-dessus, dans l'ordre où ils ont été ajoutés.
Donc : **ajoute d'abord le fond, ensuite ce qui va dessus**.

### 2.1 Les structures de base (`type.h`)

Elles s'écrivent avec des **initialiseurs nommés** (C++20, comme en C99) ; les champs omis
gardent leur valeur par défaut :

```cpp
Transform{ .position{137, 80}, .scale{150, 150} }
Style{ .color{68, 55, 75, 255} }            // couleur par défaut : blanc opaque
Style{ .color{255, 255, 255}, .opacity = 0.5f }
```

Astuce : une couleur Figma `#44374B` se lit `0x44, 0x37, 0x4B` → `{68, 55, 75}`, ou
directement `{0x44, 0x37, 0x4B, 0xFF}`.

### 2.2 `Window` : la racine

```cpp
Window window("PemuOS", Transform{ .scale{1080, 720} });
window.style.color = {0x14, 0x14, 0x14, 255};   // le constructeur met du noir : changer APRÈS
SDL_Renderer* r = window.GetRenderer();          // à passer à tous les autres nodes
```

- `scale` est la taille **logique** : tu places tout dans ces coordonnées, SDL met à l'échelle
  vers l'écran réel (bandes noires si les proportions diffèrent). Avec `{1080, 720}`, tu peux
  **recopier directement les coordonnées du Figma**.
- `Window(..., true)` = plein écran (à utiliser sur le Pi).
- `SDL_Init(SDL_INIT_VIDEO)` et `TTF_Init()` doivent être appelés **avant** de créer la fenêtre et
  les textes.

### 2.3 `Rect`

```cpp
auto card = std::make_unique<Rect>(r, Transform{ .position{0, 0}, .scale{150, 150} },
                                   Style{ .color{0x44, 0x37, 0x4B, 255} });
card->radius = 24.f;          // coins arrondis
// contour au lieu de plein :
auto border = std::make_unique<Rect>(r, Transform{ .scale{150, 150} }, Style{ .color{0x99, 0x00, 0xFF, 255} }, false);
border->thickness = 4.f;
border->radius = 24.f;
```

(`auto` = « le compilateur devine le type », ici `std::unique_ptr<Rect>`.)

### 2.4 `Text`

```cpp
auto title = std::make_unique<Text>(r, "LUMEN QUEST", "assets/fonts/DejaVuSans.ttf", 14,
                                    Transform{ .position{12, 119} }, Style{ .color{255, 255, 255} });
title->SetText("DEEP BLUE");   // recrée la texture seulement si le texte change
```

- Après création, `transform.scale` contient la **taille du texte rendu** : utile pour centrer
  (`(largeurParent - title->transform.scale.x) / 2`).
- Pas de retour à la ligne : un titre trop long dépasse. Coupe-le toi-même
  (`name.substr(0, 14) + "…"`).
- Le chemin de la police est relatif au **dossier courant**, pas à l'exécutable. Lance le
  programme depuis `build/`, ou construis le chemin avec `SDL_GetBasePath()` comme le fait
  déjà `btnTest` pour le core.

### 2.5 `Image`

```cpp
auto icon = std::make_unique<Image>(r, "assets/icons/settings.png",
                                    Transform{ .position{12, 130}, .scale{40, 40} }, Style{});
if (!icon->IsLoaded()) { SDL_Log("icône introuvable"); }
```

- `scale{0, 0}` = taille d'origine ; une seule dimension (ex. `{40, 0}`) = l'autre garde les proportions.
- `style.color` teinte l'image (blanc = pas de teinte), `style.opacity` l'estompe.
- `Load("autre.png")` change l'image.

### 2.6 `Line` et `Circle`

```cpp
auto divider = std::make_unique<Line>(r, Position{13, 112}, Position{53, 112}, Style{ .color{80, 80, 80} });
auto dot = std::make_unique<Circle>(r, Position{15, 15}, 15.f, Style{ .color{0x99, 0x00, 0xFF} });
```

Attention : pour `Circle`, `transform.position` est le **centre**, pas le coin.

### 2.7 `Button`

Un rectangle arrondi + un texte centré, avec un état « focus » et une action :

```cpp
auto btn = std::make_unique<Button>(r, "Jouer", font, 20, Transform{ .position{20, 50}, .scale{160, 48} },
                                    Style{ .color{60, 60, 80} });
btn->onPress = [&]() { /* ... */ };
btn->SetFocused(true);
btn->Press();      // appelle onPress
```

Pour la grille du Figma, `Button` ne suffit pas (image + bordure + titre en bas) : tu feras
ta propre classe `GameTile` (voir section 6), sur le même principe.

### 2.8 Construire un arbre

```cpp
Rect* panel = static_cast<Rect*>(window.AddChild(std::make_unique<Rect>(r, /*...*/)));
panel->AddChild(std::make_unique<Text>(r, "titre", font, 18, Transform{ .position{10, 10} }, Style{}));
// ...
window.Render();                       // dessine TOUT l'arbre
SDL_RenderPresent(window.GetRenderer());
```

`AddChild` renvoie un `Node*` ; `static_cast<Rect*>` le convertit en `Rect*` (on sait que c'en
est un). Plus simple : garder `x.get()` avant le `std::move` (section 1.6).

Ce qu'il faut retenir :

- Tout ce qui est ajouté avec `AddChild` est détruit avec son parent : **pas de `delete`**.
- Ne retire pas un node pendant que lui-même est en train de s'exécuter (dans son `onPress`) :
  note ce qu'il faut faire et fais-le dans la boucle principale.
- Pas de « clipping » : un enfant qui dépasse de son parent est dessiné quand même. Une image
  carrée dans une carte aux coins arrondis dépassera aux coins (voir 6.4).

---

## 3. Git au quotidien

### 3.1 Première fois

```sh
git clone --recursive https://github.com/yunis974/PemuOS_interface.git
cd PemuOS_interface
git config user.name "Ton Nom"
git config user.email "ton@email"
```

`--recursive` récupère aussi `external/NRL` et `external/nds_frontend` (sous-modules).

### 3.2 Le cycle normal : une branche par tâche

```sh
git switch master
git pull                                   # récupérer le travail des autres
git submodule update --init --recursive    # remettre les sous-modules à jour
git switch -c menu-grille                  # nouvelle branche pour TA tâche

# ... tu codes ...

git status                                 # qu'est-ce qui a changé ?
git diff                                   # le détail
git add src/MainMenu.cpp include/MainMenu.hpp
git commit -m "Menu : grille de 15 cases"
git push -u origin menu-grille             # la première fois ; ensuite juste "git push"
```

Puis ouvre une **Pull Request** sur GitHub (bouton « Compare & pull request ») vers `master`.
Ne pousse pas directement sur `master`.

Bonnes habitudes :

- Des petits commits qui font une chose (« Grille : navigation », « Grille : bordure de sélection »).
- `git add fichier` plutôt que `git add .` (pour ne pas committer `build/` ou des fichiers perso).
- Ne modifie pas `external/*` depuis ce dépôt : ce sont d'autres dépôts. S'il manque quelque chose
  dans NRL, demande à Yûnis.

### 3.3 Récupérer master pendant que tu travailles

```sh
git switch master && git pull
git switch menu-grille
git merge master          # fait entrer les nouveautés de master dans ta branche
```

### 3.4 Résoudre un conflit

Un conflit arrive quand toi et quelqu'un d'autre avez modifié les mêmes lignes. Git s'arrête et
marque le fichier :

```
<<<<<<< HEAD
    Window window("PemuOS", Transform{ .scale{1080, 720} });   // ta version
=======
    Window window("PemuOS", Transform{ .scale{800, 480} });    // la version de master
>>>>>>> master
```

1. `git status` liste les fichiers en conflit (« both modified »).
2. Ouvre chaque fichier, garde la bonne version (ou un mélange), **supprime les lignes
   `<<<<<<<`, `=======`, `>>>>>>>`**. VS Code propose des boutons « Accept Current / Incoming / Both ».
3. Recompile pour vérifier.
4. `git add fichier` puis `git commit` (le message est déjà prérempli).

Pour tout annuler et revenir à avant le merge : `git merge --abort`.

### 3.5 Petits secours

| Situation | Commande |
|---|---|
| Annuler mes modifs d'un fichier (non commitées) | `git restore fichier` |
| Retirer un fichier du prochain commit | `git restore --staged fichier` |
| Corriger le message du dernier commit (pas encore poussé) | `git commit --amend` |
| Mettre mes modifs de côté le temps d'un pull | `git stash` puis `git stash pop` |
| Voir l'historique | `git log --oneline --graph` |
| `external/NRL` en « detached HEAD » | normal pour un sous-module, ne rien faire |

---

## 4. Commandes utiles

```sh
# Dépendances (Arch Linux)
sudo pacman -S cmake gcc pkgconf sdl3 sdl3_ttf sdl3_image gdb

# Configurer (une fois, ou quand le CMakeLists change)
cmake -S . -B build
# Compiler (à chaque modification)
cmake --build build -j
# Lancer depuis build/ (les chemins "assets/..." sont relatifs au dossier courant)
cd build && ./pemuos_interface

# Repartir de zéro si le build est bizarre
rm -rf build && cmake -S . -B build && cmake --build build -j

# Déboguer un crash (segfault) : le build est en Debug par défaut
gdb ./pemuos_interface      # puis "run", et "bt" après le crash pour voir où

# Tester sans écran (ex. en SSH)
SDL_VIDEO_DRIVER=offscreen ./pemuos_interface
# Forcer le backend du Pi (sans X11 ni Wayland)
SDL_VIDEO_DRIVER=kmsdrm ./pemuos_interface
```

- Les nouveaux `src/*.cpp` sont pris automatiquement par le CMake (`GLOB` + `CONFIGURE_DEPENDS`),
  pas besoin de modifier `CMakeLists.txt`.
- Dans VS Code : `Ctrl+Shift+B` lance la tâche « build pemuos_interface ».
- Lis les **warnings** : le projet compile avec `-Wall -Wextra`, un warning est souvent un bug.

---

## 5. Démêler `main.cpp`

### 5.1 Ce qui ne va pas aujourd'hui

`src/main.cpp` mélange tout : initialisation SDL, création des éléments du menu, chemin de ROM
codé en dur, lancement du jeu, et boucle principale. Concrètement :

- `ROM_PATH` pointe vers `/home/yunis/Downloads/...` : ne marche que chez Yûnis.
- **N'importe quel clic de souris** lance le jeu (`SDL_EVENT_MOUSE_BUTTON_DOWN`) ; la console n'a
  pas de souris, et le bouton `launchGame` ne sert à rien (`onPress` commenté).
- Une fois en jeu, on ne revient jamais au menu (`frontend_game_stop()` n'est jamais appelé),
  et `frontend_game_shutdown()` n'est pas appelé avant de quitter.
- `title` et `launchGame` sont dessinés à la main un par un au lieu d'être des enfants de `window`.
- Le menu et la boucle vont grossir : tout dans `main()` deviendra illisible.

### 5.2 Le découpage visé

```
src/main.cpp          : init SDL/TTF, crée Window + MainMenu, boucle principale, états Menu/Jeu, nettoyage
include/MainMenu.hpp  : classe MainMenu (tout l'écran du Figma)
src/MainMenu.cpp
include/GameTile.hpp  : une case de la grille (fond, artwork, titre, bordure de sélection)
src/GameTile.cpp
include/GameCard.hpp  : (existe déjà) les données d'un jeu : nom + chemin de la ROM
```

Plus tard, si `MainMenu.cpp` devient long : `Sidebar` et `PageIndicator` dans leurs propres fichiers.

L'idée : **`main.cpp` ne sait pas comment le menu est dessiné**, et **`MainMenu` ne sait pas
comment on lance un jeu**. Le menu dit seulement « l'utilisateur a choisi ce jeu ».

### 5.3 Ce que `main.cpp` devrait devenir (squelette)

À toi de le remplir, mais la forme générale est celle-ci :

```cpp
enum class AppState { Menu, Game };

int main()
{
    // 1. SDL_Init + TTF_Init (déjà là)
    {
        Window window("PemuOS", Transform{ .scale{1080, 720} });
        MainMenu* menu = /* créer avec make_unique, puis window.AddChild(...) */;
        AppState state = AppState::Menu;

        while (running)
        {
            // 2. événements : SDL_EVENT_QUIT partout ;
            //    en Menu  -> menu->HandleEvent(event)
            //    en Jeu   -> touche "retour au menu" -> frontend_game_stop(), state = Menu
            // 3. si le menu a un jeu choisi -> frontend_game_start(...), state = Game
            // 4. dessin : en Menu -> window.Render() + SDL_RenderPresent
            //             en Jeu  -> frontend_game_frame(false)   (fait déjà le RenderPresent)
        }
        frontend_game_shutdown();
    }
    // 5. TTF_Quit + SDL_Quit
}
```

Pour que le menu « réponde » sans connaître le frontend, deux façons simples :

- une méthode `const GameCard* TakeChosenGame()` que `main` appelle à chaque tour
  (renvoie `nullptr` si rien n'a été choisi) ;
- ou un `std::function<void(const GameCard&)> onGameChosen;` dans `MainMenu`, que `main` remplit
  avec une lambda (même principe que `Button::onPress`).

La première est la plus facile à suivre et à déboguer : commence par elle.

### 5.4 Ordre conseillé pour le refactor

1. Branche `menu-refactor`. Créer `MainMenu` qui affiche juste le titre actuel → ça compile, ça marche.
2. Déplacer le bouton dans `MainMenu`, remplacer le clic souris par `Entrée` / bouton A.
3. Ajouter l'état `AppState` et le retour au menu (`Échap` en jeu → `frontend_game_stop()`).
4. Remplacer `ROM_PATH` par la variable d'environnement `PEMU_ROM_DIR` (sur le Pi : `/roms`) :
   `const char* dir = SDL_getenv("PEMU_ROM_DIR");` (`nullptr` si elle n'existe pas).
5. Commit + PR. **Ensuite seulement**, commencer la grille du Figma (section 6).

Faire le refactor avant le nouveau design évite de mélanger « je déplace du code » et
« j'ajoute des fonctionnalités » dans la même PR.

---

## 6. Plan de réalisation du menu

Maquette : [Figma « Menu Pemu »](https://www.figma.com/design/ZGlz44xIBtIXomYDYOCHpV/Untitled?node-id=120-2).
Capture au 2026-12-08 (l'image de 3DS à droite est une référence d'inspiration, pas une partie de l'écran) :

![Maquette du menu](maquette_menu.png)

### 6.1 Mesures relevées dans le Figma

Coordonnées relatives au fond (coin haut-gauche = 0,0), en pixels du Figma. L'écran fait
**1080 × 720** : avec une `Window` de cette taille logique, tu recopies les valeurs telles quelles.
Les valeurs marquées « ≈ » sont lues sur la capture : vérifie-les dans Figma (clic sur l'élément,
onglet **Inspect / Dev Mode** à droite).

| Élément | Position | Taille | Style |
|---|---|---|---|
| Fond | 0, 0 | 1080 × 720 | `#141414` |
| Grille (`GameGrid`) | 137, 80 | 846 × 498 | 5 colonnes × 3 lignes, cases de 150 × 150, pas de **174** (150 + 24 d'espace) |
| Case avec jeu (`GameCard`) | dans la grille | 150 × 150 | fond `#44374B`, rayon 24, artwork 150 × 150 dessous |
| Titre d'une case | 12, 119 dans la case | ≈ 100 × 19 | blanc, 14 px, Nunito ExtraBold, MAJUSCULES |
| Case sélectionnée | — | — | bordure 4 px `#9900FF` + halo violet (ombre 18 px, `rgba(153,0,255,0.45)`) |
| Case vide (`EmptySlot`) | dans la grille | 150 × 150 | `#44374B` à 40 % → `{68, 55, 75, 102}`, rayon 24 |
| Indicateur de pages | 463, 616 | 195 × 30 | 4 points ≈ 30 px, sélectionné violet `#9900FF`, autres gris (≈ `#6E6E6E`) |
| Barre latérale | 0, 0 | ≈ 65 × 346 | gris un peu plus clair que le fond, coin bas-droit arrondi |
| Horloge | 7, 10 | 50 × 25 | « 20:00 », blanc, 18 px, Nunito ExtraBold |
| Icône Wi-Fi | ≈ 20, 47 | 24 × 18 | |
| Icône batterie | ≈ 16, 80 | 33 × 16 | |
| Séparateur | 13, 112 | 40 × 1 | ligne grise |
| Icône Réglages (clé) | ≈ 12, 130 | ≈ 40 × 40 | |
| Icône Web (globe) | 12, 201 | 40 × 40 | |
| Icône Amis | 12, 266 | 40 × 40 | |

Ressources à récupérer :

- **Police** : la maquette utilise **Nunito ExtraBold** (licence libre OFL, sur Google Fonts).
  Ajoute `Nunito-ExtraBold.ttf` + son fichier de licence dans `assets/fonts/`, comme DejaVu.
  En attendant, DejaVuSans marche.
- **Icônes** : exporte-les depuis Figma en PNG (sélection → panneau *Export* en bas à droite,
  `2x` pour qu'elles restent nettes) dans `assets/icons/`.
- **Artworks** des 4 jeux d'exemple : exporte-les aussi pour tester ; plus tard ils seront remplacés
  par l'icône du jeu lue dans la ROM (6.6).

### 6.2 Les classes

```
Window (1080x720, fond #141414)
└── MainMenu : Node
    ├── Sidebar          (Rect + Text horloge + Images + Line)
    ├── grille : Node    (juste un conteneur placé en 137, 80)
    │   ├── GameTile x15 (position = colonne*174, ligne*174)
    └── PageIndicator    (4 Circle)
```

`GameTile` (une case) — la déclaration ressemble à ceci, à toi d'écrire le `.cpp` :

```cpp
class GameTile : public Node
{
public:
    GameTile(SDL_Renderer* r, const std::string& fontPath, Position pos);

    void SetGame(const GameCard* game);   // nullptr = case vide
    void SetSelected(bool s);

private:
    Rect* glow = nullptr;        // halo, derrière tout
    Rect* background = nullptr;
    Image* artwork = nullptr;
    Text* title = nullptr;
    Rect* border = nullptr;      // contour violet, devant tout
};
```

Indices pour le `.cpp` :

- Dans le constructeur : crée les enfants **dans l'ordre de dessin** (halo, fond, artwork, titre,
  bordure) avec `make_unique`, garde le pointeur brut, `AddChild(std::move(...))`.
  `Button::Button` dans `external/NRL/src/button.cpp` fait exactement ça : lis-le, c'est ton modèle.
- `SetSelected` change seulement `border->style.visible` et `glow->style.visible`.
- `SetGame(nullptr)` : cache artwork + titre, fond à 40 % d'opacité. Sinon : `artwork->Load(...)`,
  `title->SetText(...)`, fond opaque.
- Le **halo** : NRL n'a pas d'ombre floue. Un `Rect` arrondi un peu plus grand (ex. 8 px de plus de
  chaque côté, position `{-8, -8}`), violet, `opacity` ≈ 0.3, suffit pour l'effet.

`MainMenu` garde les données et la sélection :

```cpp
std::vector<GameCard> games;         // tous les jeux trouvés
std::vector<GameTile*> tiles;        // les 15 cases (possédées par la grille, via AddChild)
int selected = 0;                    // index dans la page (0..14)
int page = 0;
```

Le jeu affiché dans la case `i` de la page `p` est `games[p * 15 + i]` (s'il existe).

### 6.3 Navigation à la croix / au clavier

Avec 5 colonnes, l'index `i` correspond à `ligne = i / 5` et `colonne = i % 5`. Les déplacements :

```cpp
case SDLK_RIGHT: if (col < 4) selected++; else /* page suivante, colonne 0 */; break;
case SDLK_LEFT:  if (col > 0) selected--; else /* page précédente, ou focus sur la Sidebar */; break;
case SDLK_DOWN:  if (row < 2) selected += 5; break;
case SDLK_UP:    if (row > 0) selected -= 5; break;
```

Les événements SDL3 à gérer dans `MainMenu::HandleEvent(const SDL_Event& e)` :

- clavier : `e.type == SDL_EVENT_KEY_DOWN`, touche dans `e.key.key` (`SDLK_UP`, `SDLK_RETURN`, `SDLK_ESCAPE`…) ;
- manette : `SDL_EVENT_GAMEPAD_BUTTON_DOWN`, bouton dans `e.gbutton.button`
  (`SDL_GAMEPAD_BUTTON_DPAD_UP`, `SDL_GAMEPAD_BUTTON_SOUTH` = A…). Il faut avoir initialisé
  `SDL_INIT_GAMEPAD` et ouvert la manette (`SDL_OpenGamepad`) à l'événement `SDL_EVENT_GAMEPAD_ADDED`.
  Commence par le clavier, la manette en second.

Après chaque déplacement : `tiles[ancien]->SetSelected(false); tiles[nouveau]->SetSelected(true);`.
Interdis la sélection d'une case vide (ou accepte-la mais ignore « A » dessus : à décider avec l'équipe).

### 6.4 Pièges connus avec NRL

- **Coins de l'artwork** : pas de clipping, une image carrée dépasse des coins arrondis. Solutions
  simples : exporter les artworks depuis Figma **avec les coins déjà arrondis** (PNG transparent),
  ou réduire l'image et la centrer (ex. 110 × 110) dans la case.
- **Titre lisible** : sur la maquette le titre est en bas, sur l'artwork. Si un artwork est clair,
  ajoute un `Rect` noir semi-transparent derrière le titre.
- **Pas d'anti-aliasing** : les arrondis seront un peu crénelés. Normal pour l'instant.
- Les **textes** sont mesurés après création (`transform.scale`) : pour centrer, crée d'abord, place ensuite.

### 6.5 Étapes, dans l'ordre (une PR par étape ou deux)

1. **Refactor** de `main.cpp` (section 5). Rien de visuel ne change.
2. **Fond + grille vide** : `Window` 1080 × 720, 15 `GameTile` vides au bon endroit. Compare avec le Figma.
3. **Sélection + navigation** clavier, bordure violette qui bouge.
4. **Données** : une liste de `GameCard` en dur (les 4 jeux de la maquette), titres + artworks exportés.
5. **Lancer un jeu** : Entrée sur une case → `main` démarre le jeu ; Échap en jeu → retour au menu,
   la sélection est conservée.
6. **Vrais jeux** : lister les `.nds` de `PEMU_ROM_DIR` avec `std::filesystem::directory_iterator`
   (`#include <filesystem>`), un `GameCard` par fichier, le nom du fichier comme titre.
7. **Pages** : plus de 15 jeux → `PageIndicator`, passage à la page suivante en fin de ligne.
8. **Barre latérale** : horloge (`SDL_GetCurrentTime` + `SDL_TimeToDateTime`, mise à jour une fois
   par seconde, pas à chaque image), icônes. Wi-Fi/batterie : icônes fixes pour commencer.
9. **Manette** (6.3).
10. Plus tard : titre et icône lus dans l'en-tête de la ROM NDS (6.6), focus sur la barre latérale
    (Réglages / Web / Amis), animations.

À chaque étape : ça compile sans warning, ça se lance, tu compares avec la capture, tu commites.

### 6.6 Plus tard : titre et icône depuis la ROM

Le menu final doit afficher le vrai titre et l'icône du jeu, lus dans l'**en-tête NDS** de la ROM
(la bannière contient une icône 32 × 32 et le titre en UTF-16). C'est une étape à part entière :
on en parlera quand les étapes 1 à 7 marchent. Garde juste en tête que `GameCard` recevra alors
une icône en plus du nom et du chemin.

---

## 7. Checklist avant une PR

- [ ] `git pull` de `master` + merge dans ta branche, conflits réglés.
- [ ] `cmake --build build` : aucun warning nouveau.
- [ ] Le programme se lance, navigue, et se ferme proprement (fenêtre fermée ou Échap au menu).
- [ ] Aucun chemin vers `/home/...` dans le code.
- [ ] Pas de `build/` ni de fichiers perso dans le commit (`git status`).
- [ ] Une entrée ajoutée en haut du journal dans `DEVLOG.md` (date, ce qui a été fait, ce qui reste).
- [ ] La PR explique en 2-3 phrases ce qu'elle change, avec une capture d'écran si c'est visuel.
