#include <SDL3/SDL.h>
#include "type.h"
#include "window.hpp"
#include "text.hpp"
#include "button.hpp"
#include <iostream>
#include "frontend_game.h"



void btnTest(SDL_Renderer *r)
{
    frontend_game_start(r, "/home/yunis/Projets/Embarqué/PemuOS_interface/external/nds_frontend/cores/melondsds_libretro.so", "/home/yunis/Downloads/0434 - New Super Mario Bros. (U)(Psyfer)/0434 - New Super Mario Bros. (U)(Psyfer).nds");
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
        Window window("PemuOS", Transform{ .scale{800, 480} });
        Text title(window.GetRenderer(), "PemuOS", "assets/fonts/DejaVuSans.ttf", 20,
                   Transform{ .position{20, 20}, .scale{10, 10} },
                   Style{ .color{255, 255, 255}, .visible{true} });

        Button launchGame(window.GetRenderer(), "lancer jeu", "assets/fonts/DejaVuSans.ttf", 20, 
                            Transform{.position{20, 50}, .scale{50, 50}},
                            Style{.color{255, 0 ,0}, .visible{true}}
                        );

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
                    btnTest(window.GetRenderer());
                    gameRunning = true;
                    break;

                default:
                    break;
                }
                
            }
            if (!gameRunning)
            {
                window.Render();
                title.Render();
                launchGame.Render();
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
