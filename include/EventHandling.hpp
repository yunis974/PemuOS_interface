#pragma once

#include <SDL3/SDL.h>

// L'appli est soit dans le menu, soit en jeu.
// Les événements sont lus dans les deux cas : seul ce qu'on en fait change.
enum class AppState { Menu, Game };

struct App
{
    bool running = true;
    AppState state = AppState::Menu;
    SDL_Renderer *renderer = nullptr;   // celui de la fenêtre, partagé avec le jeu
};

// La SEULE boucle SDL_PollEvent du programme : à appeler une fois par image,
// en menu comme en jeu (c'est elle qui met à jour le clavier/manette lus par l'émulateur).
void EventHandling_Loop(App &app);
