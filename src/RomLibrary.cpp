#include "RomLibrary.hpp"
#include "RomFinder.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

// Dossier des icônes : à côté de l'exécutable (build/cache/), quel que soit
// le dossier depuis lequel on lance le programme.
static fs::path cache_dir()
{
    return fs::path(SDL_GetBasePath()) / "cache";
}

std::optional<GameCard> rom_lire(const std::string &rom_path)
{
    uint8_t b[TAILLE_BANNIERE];
    if (!lire_banniere(rom_path.c_str(), b))
        return std::nullopt;                       // pas une ROM : pas de carte

    char buf[256];
    lire_titre(b, buf, sizeof buf);

    // Le titre DS = "Titre\nSous-titre\nÉditeur" : on garde la première ligne
    std::string titre = buf;
    titre = titre.substr(0, titre.find('\n'));
    if (titre.empty())
        titre = fs::path(rom_path).stem().string();   // bannière sans titre : nom du fichier

    std::error_code ec;
    fs::create_directories(cache_dir(), ec);
    std::string icone = (cache_dir() / (fs::path(rom_path).stem().string() + ".bmp")).string();
    if (!ecrire_icone(icone.c_str(), b))
        icone = "";                                // pas d'icône, on garde EmptySlot

    return GameCard(titre, rom_path, icone);
}

std::vector<GameCard> RomLibrary_scan(const std::string &dossier)
{
    std::vector<GameCard> cartes;

    std::error_code ec;
    fs::recursive_directory_iterator it(dossier, fs::directory_options::skip_permission_denied, ec);
    if (ec) {
        SDL_Log("[ROMS]Impossible d'ouvrir %s : %s", dossier.c_str(), ec.message().c_str());
        return cartes;
    }

    for (const auto &f : it) {
        if (!f.is_regular_file() || f.path().extension() != ".nds")
            continue;
        if (auto carte = rom_lire(f.path().string())) {
            SDL_Log("[ROMS]%s", carte->getGameName().c_str());
            cartes.push_back(*carte);
        }
    }

    // L'ordre de parcours du disque est aléatoire : on trie pour un menu stable
    std::sort(cartes.begin(), cartes.end(), [](const GameCard &a, const GameCard &b) {
        return a.getGameName() < b.getGameName();
    });

    SDL_Log("[ROMS]%zu jeu(x) trouvé(s) dans %s", cartes.size(), dossier.c_str());
    return cartes;
}
