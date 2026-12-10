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
    
    ){}
};

std::vector<std::unique_ptr<ImageIcon> > icon_vec;
std::unique_ptr<Image> bg;

static void create_grid(SDL_Renderer *r)
{
    for (int y = 0; y < ROW; y++)
    {
        for (int x = 0; x < COL; x++)
        {
            icon_vec.push_back(std::make_unique<ImageIcon>(r, ICON_GRID_PATH, BASE_X + x * OFFSET, BASE_Y + y * OFFSET));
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
                                  BG_PATH,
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


bool menu_init(SDL_Renderer *rd)
{
    if(!rd)
    {
        SDL_Log("[MENU]SDL Renderer error \n");
        return false;
    }

    create_grid(rd);
    create_background(rd);

    return true;
}


void menu_draw()
{
    bg->Draw();
    draw_icon_grid();
}