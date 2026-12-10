#pragma once

#include "image.hpp"
#include "rect.hpp"
#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include <memory>
#include <optional>
#include "GameCard.hpp"

// Relatifs à l'exécutable : CMake copie assets/ dans build/ à chaque compilation,
// donc ça marche aussi sur la Pi, quel que soit le dossier de lancement.
#define ICON_GRID_PATH "assets/png/EmptySlot .png"
#define BG_PATH "assets/png/bg.png"
#define CURSOR_PATH "assets/png/cursor.png"
#define ASSET(chemin) (std::string(SDL_GetBasePath()) + (chemin))

enum class MenuAction { None, LaunchGame };

// cartes : les jeux trouvés par RomLibrary_scan, un par case (les cases en trop restent vides)
bool menu_init(SDL_Renderer *rd, const std::vector<GameCard> &cartes);

void menu_draw();

// Un appui de bouton (événement, pas polling) : déplace le curseur ou valide.
MenuAction menu_on_button(SDL_GamepadButton button);

// Case sélectionnée, de 0 à ROW*COL-1 (ligne par ligne)
int menu_get_selected();

// Le jeu de la case sélectionnée, ou nullptr si la case est vide
const GameCard *menu_get_selected_game();



