#pragma once

#include <optional>
#include <string>
#include <vector>
#include "GameCard.hpp"

// Lit la ROM, écrit son icône dans <dossier de l'exécutable>/cache/, et renvoie la carte du jeu.
// Renvoie std::nullopt si ce n'est pas une ROM lisible.
std::optional<GameCard> rom_lire(const std::string &rom_path);

// Lit toutes les .nds du dossier ET de ses sous-dossiers, triées par nom.
std::vector<GameCard> RomLibrary_scan(const std::string &dossier);
