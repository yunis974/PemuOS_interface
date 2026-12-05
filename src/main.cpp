#include <SDL3/SDL.h>
#include "type.h"
#include "window.hpp"
#include "text.hpp"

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
        Window window("PemuOS", Transform{ .scale{800, 480} });
        Text title(window.GetRenderer(), "PemuOS", "assets/fonts/DejaVuSans.ttf", 20,
                   Transform{ .position{20, 20}, .scale{10, 10} },
                   Style{ .color{255, 255, 255}, .visible{true} });

        bool running = true;
        while (running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT)
                    running = false;
            }

            window.Render();
            title.Render();
            SDL_RenderPresent(window.GetRenderer());
            SDL_Delay(16);
        }
    }

    TTF_Quit();
    SDL_Quit();
    return 0;
}
