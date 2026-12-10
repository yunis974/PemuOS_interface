#include <SDL3/SDL.h>
#include "type.h"
#include "window.hpp"
#include "text.hpp"
#include "frontend_game.h"
#include "menu.hpp"
#include "controller.hpp"
#include "EventHandling.hpp"
#include "RomLibrary.hpp"

#include <cstdlib>
#include <string>

// Dossier des ROMs si PEMU_ROM_DIR n'est pas définie (PC de dev).
// Sur la Pi, PEMU_ROM_DIR=/roms (voir docs/ENV.md). Sous-dossiers compris.
#define DEFAULT_ROM_DIR "/home/yunis/DATA TRANSFER/RomsEtTruc/rom"

// Renvoie la variable d'environnement, ou `defaut` si elle est absente ou vide
static std::string env_or(const char *nom, const char *defaut)
{
    const char *v = std::getenv(nom);
    return (v && v[0]) ? v : defaut;
}

int main()
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init Error: %s", SDL_GetError());
        return 1;
    }
    if (!TTF_Init()) {
        SDL_Log("TTF_Init Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    {
        Window window("PemuOS", Transform{ .scale{1080, 720} });

        std::vector<GameCard> cartes = RomLibrary_scan(env_or("PEMU_ROM_DIR", DEFAULT_ROM_DIR));

        menu_init(window.GetRenderer(), cartes);
        Controller_gamepad_init();   // pas grave si aucune manette : on la prendra au branchement

        App app;
        app.renderer = window.GetRenderer();

        while (app.running) {
            // Toujours lu, en menu comme en jeu
            EventHandling_Loop(app);

            // Seul l'affichage dépend de l'état
            if (app.state == AppState::Menu) {
                window.Render();
                menu_draw();
                SDL_RenderPresent(window.GetRenderer());
                SDL_Delay(16);
            } else {
                frontend_game_frame(true);
            }
        }

        // Fenêtre fermée en plein jeu : sauvegarde la SRAM et décharge le core
        frontend_game_shutdown();
    }

    TTF_Quit();
    SDL_Quit();
    return 0;
}
