#include "menu.hpp"


#define ROW 3
#define COL 5

#define OFFSET 150

#define ICON_SIZE (float)130

#define OFFSET_X 20
#define OFFSET_Y -20

#define SCREEN_WIDTH 1080
#define SCREEN_HEIGHT 720

constexpr int GRID_WIDTH  ((ICON_SIZE + (OFFSET- ICON_SIZE)) * COL);
constexpr int GRID_HEIGHT ((ICON_SIZE + (OFFSET - ICON_SIZE)) * ROW);

constexpr int BASE_X (((SCREEN_WIDTH / 2) - (GRID_WIDTH / 2)) + OFFSET_X);
constexpr int BASE_Y (((SCREEN_HEIGHT / 2) - (GRID_HEIGHT / 2)) + OFFSET_Y);



class Icon : public Rect
{
public:
    static constexpr float icon_size = ICON_SIZE;

    Icon(SDL_Renderer * rd, float x, float y)
    : Rect( rd, 
            Transform{ 
                    .position{x , y},
                    .scale{ icon_size, icon_size}
            } ,
            Style {
                    .color{33,33,33, 255},
            }  
        )
        {
            radius = 15.f;
        }
};

class ImageIcon : public Image
{
public:  
    ImageIcon(SDL_Renderer * rd, const std::string& path, float x, float y)
    : Image(    rd,
                path,
                Transform{
                            .position{x, y},
                            .scale{ICON_SIZE, ICON_SIZE},
                },
                Style{
                            .color{255, 255, 255},
                            .opacity{1.f},
                            .visible{true}
                }
    
    ){};

    std::optional<GameCard> game;
};

std::vector<std::unique_ptr<ImageIcon> > icon_vec;
std::unique_ptr<Image> bg;
std::unique_ptr<Image> cursor;

static int selected = 0;   // index dans icon_vec


static void create_grid(SDL_Renderer *r)
{
    for (int y = 0; y < ROW; y++)
    {
        for (int x = 0; x < COL; x++)
        {
            icon_vec.push_back(std::make_unique<ImageIcon>(r, ASSET(ICON_GRID_PATH), BASE_X + x * OFFSET, BASE_Y + y * OFFSET));
        }
    }
}



static void draw_icon_grid()
{
    for (auto& ic : icon_vec)
    {
        ic->Draw();
    }
}

static void create_background(SDL_Renderer *rd)
{
    bg = std::make_unique<Image>(
                                  rd,
                                  ASSET(BG_PATH),
                                  Transform{
                                            .position{0, 0},
                                            .scale{SCREEN_WIDTH, SCREEN_WIDTH},
                                  },
                                  Style{
                                        .color{255, 255, 255},
                                        .opacity{1.f},
                                        .visible{true},
                                  } 
    ); 
};


static void create_cursor(SDL_Renderer *rd)
{
    cursor = std::make_unique<Image>(
                                    rd,
                                    ASSET(CURSOR_PATH),
                                    Transform{
                                            .position{icon_vec[selected]->transform.position},
                                            .scale{ICON_SIZE + 2, ICON_SIZE + 2},
                                    },
                                    Style{
                                          .color{255, 255, 255, 255},
                                          .opacity{1.f},
                                          .visible{true}
                                    }
    );

}

// Le curseur suit la case sélectionnée
static void place_cursor()
{
    const Position &p = icon_vec[selected]->transform.position;
    cursor->transform.position = { p.x, p.y };
}

bool menu_init(SDL_Renderer *rd, const std::vector<GameCard> &cartes)
{
    if(!rd)
    {
        SDL_Log("[MENU]SDL Renderer error \n");
        return false;
    }

    create_grid(rd);

    for (size_t i = 0; i < cartes.size() && i < icon_vec.size(); i++) {
        icon_vec[i]->game = cartes[i];
        if (!cartes[i].getIconPath().empty())
            icon_vec[i]->Load(cartes[i].getIconPath());   // remplace l'image EmptySlot
    }

    create_background(rd);
    create_cursor(rd);
    place_cursor();




    return true;
}


void menu_draw()
{
    bg->Draw();
    draw_icon_grid();
    cursor->Draw();
}

MenuAction menu_on_button(SDL_GamepadButton button)
{
    int row = selected / COL;
    int col = selected % COL;

    switch (button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP:    
            if (row > 0)       row--; 
            break;

        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:  
            if (row < ROW - 1) row++; 
            break;

        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: 
            if (col > 0)       col--; 
            break;

        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: 
            if (col < COL - 1) col++; 
            break;

        case SDL_GAMEPAD_BUTTON_SOUTH:      
            return MenuAction::LaunchGame;

        default:                            
            return MenuAction::None;
    }

    selected = row * COL + col;
    place_cursor();
    return MenuAction::None;
}

int menu_get_selected()
{
    return selected;
}

const GameCard *menu_get_selected_game()
{
    auto &ic = icon_vec[selected];
    return ic->game ? &*ic->game : nullptr;
}
