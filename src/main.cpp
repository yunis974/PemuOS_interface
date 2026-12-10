#include <SDL3/SDL.h>
#include "type.h"
#include "window.hpp"
#include "text.hpp"
#include "button.hpp"
#include <iostream>
#include <string>
#include "frontend_game.h"
#include "menu.hpp"

#define ROM_PATH "/home/yunis/Downloads/Legend of Zelda, The_ Spirit Tracks/Legend of Zelda, The - Spirit Tracks (USA) (En,Fr,Es) (Rev 1).nds"
// Relatif à l'exécutable (build/), pas au dossier courant
#define CORE "../external/nds_frontend/cores/melondsds_libretro.so"

void btnTest(SDL_Renderer *r)
{
    std::string core = std::string(SDL_GetBasePath()) + CORE;
    frontend_game_start(r, core.c_str(), ROM_PATH);
}

int main()
{
    bool gameRunning = false;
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
        Text title(window.GetRenderer(), "PemuOS", "assets/fonts/DejaVuSans.ttf", 20,
                   Transform{ .position{20, 20}, .scale{10, 10} },
                   Style{ .color{255, 255, 255}, .visible{true} });


        menu_init(window.GetRenderer());

        //launchGame.onPress = btnTest;
        bool running = true;
        while (running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                switch (event.type)
                {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if(!gameRunning){
                        btnTest(window.GetRenderer());
                        gameRunning = true;
                    }
                    break;

                default:
                    break;
                }
                
            }
            if (!gameRunning)
            {
                window.Render();
                title.Render();
                menu_draw();
                SDL_RenderPresent(window.GetRenderer());
                SDL_Delay(16);
            }
            else 
            {  
                frontend_game_frame(true);
            }


        }
    }

    TTF_Quit();
    SDL_Quit();
    return 0;
}
