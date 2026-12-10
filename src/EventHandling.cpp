#include "EventHandling.hpp"
#include "controller.hpp"
#include "menu.hpp"
#include "frontend_game.h"

#include <string>

// Relatif à l'exécutable (build/), pas au dossier courant
#define CORE "../external/nds_frontend/cores/melondsds_libretro.so"

static void launch_game(App &app)
{
    const GameCard *jeu = menu_get_selected_game();
    if (!jeu)
        return;                                    // case vide : on ne fait rien

    std::string core = std::string(SDL_GetBasePath()) + CORE;
    if (frontend_game_start(app.renderer, core.c_str(), jeu->getGamePath().c_str())) {
        app.state = AppState::Game;
    } else {
        SDL_Log("[EVENT]Impossible de lancer %s", jeu->getGameName().c_str());
    }
}

static void back_to_menu(App &app)
{
    // stop = sauvegarde SRAM + décharge la ROM. Pour un vrai menu pause,
    // il faudra plutôt arrêter d'appeler frontend_game_frame et couper le son.
    frontend_game_stop();
    app.state = AppState::Menu;
}

// Clavier -> boutons manette, pour tester le menu sans manette sur le PC
static bool key_to_button(SDL_Keycode key, SDL_GamepadButton &out)
{
    switch (key) {
    case SDLK_UP:     out = SDL_GAMEPAD_BUTTON_DPAD_UP;    return true;
    case SDLK_DOWN:   out = SDL_GAMEPAD_BUTTON_DPAD_DOWN;  return true;
    case SDLK_LEFT:   out = SDL_GAMEPAD_BUTTON_DPAD_LEFT;  return true;
    case SDLK_RIGHT:  out = SDL_GAMEPAD_BUTTON_DPAD_RIGHT; return true;
    case SDLK_RETURN: out = SDL_GAMEPAD_BUTTON_SOUTH;      return true;
    default:          return false;
    }
}

static void on_menu_button(App &app, SDL_GamepadButton button)
{
    if (menu_on_button(button) == MenuAction::LaunchGame) {
        launch_game(app);
    }
}

// Retour au menu : bouton Home, ou Select + Start (pour les manettes sans Home)
static bool is_menu_combo(SDL_GamepadButton button)
{
    if (button == SDL_GAMEPAD_BUTTON_GUIDE)
        return true;

    SDL_Gamepad *pad = Controller_get_gamepad();
    return (button == SDL_GAMEPAD_BUTTON_START && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK))
        || (button == SDL_GAMEPAD_BUTTON_BACK  && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START));
}

void EventHandling_Loop(App &app)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT:
            app.running = false;
            break;

        case SDL_EVENT_GAMEPAD_ADDED:
        case SDL_EVENT_GAMEPAD_REMOVED:
            Controller_handle_event(e);
            break;

        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
            SDL_GamepadButton button = (SDL_GamepadButton)e.gbutton.button;
            if (app.state == AppState::Menu)
                on_menu_button(app, button);
            else if (is_menu_combo(button))
                back_to_menu(app);
            break;
        }

        case SDL_EVENT_KEY_DOWN: {
            if (e.key.repeat)
                break;   // touche maintenue : un seul déplacement par appui
            if (app.state == AppState::Menu) {
                SDL_GamepadButton button;
                if (key_to_button(e.key.key, button))
                    on_menu_button(app, button);
            } else if (e.key.key == SDLK_ESCAPE) {
                back_to_menu(app);
            }
            break;
        }

        default:
            break;
        }
    }
}
