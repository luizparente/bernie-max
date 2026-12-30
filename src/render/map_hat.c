/*
 * map_hat.[ch] - The hats at the size of the map's little Bernie (see map_hat.h).
 */
#include "render/map_hat.h"

#include <stddef.h>

#include "render/paint.h"
#include "render/sprite_hat.h"

enum { BOX_W = 16, BOX_LEFT = 2 };      /* a hat's bitmap is wider than his cell by this much on each side */

/* The glyphs are sprite_hat.c's: digits are the big hat's own tones, letters the game's palette. */
BITMAP(k_santa,
       "....KKKKK.......",
       "..KK22211KK.....",
       ".KK32222221K....",
       "KWWK32222221K...",
       "KwwKWWwWWwWWwK..",
       ".KKKKKKKKKKKKK..");

BITMAP(k_bobble,
       ".......KK.......",
       "......KWWK......",
       ".....KKwwKK.....",
       "....K222211K....",
       "...K55555555K...",
       "...K32222221K...",
       "..K2132132132K..",
       "..KKKKKKKKKKKK..");

BITMAP(k_elf,
       "....KKKKK.......",
       "..KK22211KK.....",
       ".K3K3222221K....",
       "K5YK32222221K...",
       "K6YK777777777K..",
       ".KKKKKKKKKKKKK..");

BITMAP(k_trapper,
       ".....KKKKKK.....",
       "...KK222211KK...",
       "..KK32222221KK..",
       "..K5565565565K..",
       "..K6656656656K..",
       "..K5KKKKKKKK5K..",
       "..K6K......K6K..",
       "..KKK......KKK..");

BITMAP(k_trapper_side,
       ".....KKKKKK.....",
       "...KK222211KK...",
       "..KK32222255KK..",
       "..K5565565565K..",
       "..K6656656656K..",
       "..K55KKKKKKKKK..",
       "..K56K..........",
       "...KK...........");

BITMAP(k_cap,
       "......KKKK......",
       "....KK2211KK....",
       "...K32255221K...",
       "...K32222221K...",
       "..K3333333333K..",
       "..KKKKKKKKKKKK..");

BITMAP(k_cap_side,
       "......KKKK......",
       "....KK2211KK....",
       "...K32222551K...",
       "...K322222211KK.",
       "...KKKKKKK33333K",
       "..........KKKKK.");

BITMAP(k_cap_back,
       "......KKKK......",
       "....KK2211KK....",
       "...K32222221K...",
       "...K32222221K...",
       "...K3KKKKKK1K...",
       "...KKKHHHHKKK...");

BITMAP(k_top_hat,
       "....KKKKKKKK....",
       "....K322221K....",
       "....K322221K....",
       "....K322221K....",
       "....K655557K....",
       ".KKKK555555KKKK.",
       ".K111222222111K.",
       "..KKKKKKKKKKKK..");

BITMAP(k_cowboy,
       ".....KKKKKK.....",
       "....K322221K....",
       ".KK.K322221K.KK.",
       "K21KK555555KK21K",
       "K32222222222221K",
       ".KKKKKKKKKKKKKK.");

BITMAP(k_viking,
       "KK............KK",
       "K7K..KKKKKK..K7K",
       "K87KK221511KK78K",
       ".K8KK325521KK8K.",
       "..KK55555555KK..",
       "...K66666666K...",
       "...KKKKKKKKKK...");

BITMAP(k_crown,
       "...KK.KKKK.KK...",
       "...K1KK11KK1K...",
       "...K22222222K...",
       "...K32522622K...",
       "...K33333332K...",
       "...KKKKKKKKKK...");

/* The knight's, its visor up: his face is seen in it. */
BITMAP(k_helm,
       "......KKKK......",
       ".....K7887K.....",
       "....KK8998KK....",
       "...K32288211K...",
       "...K32222211K...",
       "...K55555555K...",
       "...K3......2K...",
       "...K3......2K...",
       "....K......K....");

BITMAP(k_helm_back,
       "......KKKK......",
       ".....K7887K.....",
       "....KK7889KK....",
       "...K33788921K...",
       "...K33788921K...",
       "...K55788955K...",
       "...K33788921K...",
       "...K43389221K...",
       "....K433222K....");

BITMAP(k_helm_side,
       "....KKKKKK......",
       "..KK877778K.....",
       ".K9988KK88KK....",
       ".K98KK32221KKK..",
       ".K9KK322211K21K.",
       "..KK432225K432K.",
       "....K4325KKKKK..",
       "....K435........",
       ".....K4.........");

/* From the front, from behind and from the side; how many rows of it hang below the band (the trapper's flaps, the helmet's cheeks). */
typedef struct MiniHat {
    const Bitmap *front, *back, *side;
    int below;
} MiniHat;

static const MiniHat k_hats[HAT_COUNT] = {
    [HAT_SANTA] = { &k_santa, &k_santa, &k_santa, 0 },
    [HAT_BOBBLE] = { &k_bobble, &k_bobble, &k_bobble, 0 },
    [HAT_ELF] = { &k_elf, &k_elf, &k_elf, 0 },
    [HAT_TRAPPER] = { &k_trapper, &k_trapper, &k_trapper_side, 2 },
    [HAT_CAP] = { &k_cap, &k_cap_back, &k_cap_side, 0 },
    [HAT_TOP_HAT] = { &k_top_hat, &k_top_hat, &k_top_hat, 0 },
    [HAT_COWBOY] = { &k_cowboy, &k_cowboy, &k_cowboy, 0 },
    [HAT_VIKING] = { &k_viking, &k_viking, &k_viking, 0 },
    [HAT_CROWN] = { &k_crown, &k_crown, &k_crown, 0 },
    [HAT_KNIGHT] = { &k_helm, &k_helm_back, &k_helm_side, 3 },
};

/* With both arms up his hands are beside his head: they stay in front of the hat, as if he held it on. */
static bool is_hand(SDL_Surface *surface, int x, int y, int col, int row, MiniFrame frame)
{
    uint32_t rgb = 0;
    int alpha = 0;
    return frame == MINI_CHEER && row >= 0 && (col < 2 || col >= MINI_W - 2) && paint_get(surface, x, y, &rgb, &alpha) && alpha > 0;
}

void mini_hat_paint(SDL_Surface *surface, int x, int y, Hat hat, MiniFrame frame)
{
    if (hat == HAT_NONE) {
        return;
    }
    const MiniHat *mini = &k_hats[hat];
    const bool side = frame >= MINI_SIDE_IDLE && frame <= MINI_SIDE_STEP_3;
    const bool back = frame >= MINI_BACK_IDLE && frame <= MINI_BACK_STEP_B;
    const Bitmap *bitmap = side ? mini->side : back ? mini->back : mini->front;
    for (int line = 0; line < bitmap->rows; line++) {
        const int row = 3 + mini->below - bitmap->rows + line;          /* the band's lower edge is on the head's third row */
        for (int i = 0; i < BOX_W; i++) {
            const int col = i - BOX_LEFT;
            uint32_t rgb = 0;
            if (hat_colour(hat, bitmap->lines[line][i], &rgb) && !is_hand(surface, x + col, y + row, col, row, frame)) {
                paint_put(surface, x + col, y + row, rgb, 255);
            }
        }
    }
}
