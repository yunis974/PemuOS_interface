#include "controller.hpp"
#include <iostream>

// Le seul pointeur de manette du programme : tout le monde passe par Controller_get_gamepad()
static SDL_Gamepad * gamepad;

void Controller_findGamepad()
{
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    gamepad = count > 0 ? SDL_OpenGamepad(ids[0]) : nullptr;
    SDL_free(ids);
}



bool Controller_gamepad_init()
{
    if (!SDL_Init(SDL_INIT_GAMEPAD))
    {
        SDL_Log("[CONTROLLER]Error while init controller:  %s", SDL_GetError());
        return false;
    }

    Controller_findGamepad();

    if(!gamepad)
    {
        SDL_Log("[Controller]Failed to find gamepad");
        return false;
    }

    std::cout << "[Controller]Gamepad Found" << std::endl;

    return true;
}

SDL_Gamepad *Controller_get_gamepad()
{
    return gamepad;
}

void Controller_handle_event(const SDL_Event &e)
{
    switch (e.type) {
    case SDL_EVENT_GAMEPAD_ADDED:
        if (!gamepad) {
            gamepad = SDL_OpenGamepad(e.gdevice.which);
            if (gamepad)
                std::cout << "[Controller]Gamepad connected" << std::endl;
        }
        break;

    case SDL_EVENT_GAMEPAD_REMOVED:
        if (gamepad && e.gdevice.which == SDL_GetGamepadID(gamepad)) {
            SDL_CloseGamepad(gamepad);
            std::cout << "[Controller]Gamepad disconnected" << std::endl;
            Controller_findGamepad();   // prend une autre manette s'il en reste une
        }
        break;

    default:
        break;
    }
}
