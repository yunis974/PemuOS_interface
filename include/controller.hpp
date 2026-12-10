#pragma once

#include <SDL3/SDL.h>

bool Controller_gamepad_init();
void Controller_findGamepad();
// Peut renvoyer nullptr (pas de manette). SDL_GetGamepadButton(nullptr, ...) renvoie false.
SDL_Gamepad *Controller_get_gamepad();
// Branchement / débranchement : SDL_EVENT_GAMEPAD_ADDED et SDL_EVENT_GAMEPAD_REMOVED
void Controller_handle_event(const SDL_Event &e);
