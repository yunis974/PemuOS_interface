#pragma once

#include "image.hpp"
#include "rect.hpp"
#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include <memory>

#define ICON_GRID_PATH "/home/yunis/PemuOS_interface/assets/png/EmptySlot .png"
#define BG_PATH "/home/yunis/PemuOS_interface/assets/png/bg.png"

bool menu_init(SDL_Renderer *rd);

void menu_draw();



