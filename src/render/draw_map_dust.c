#include "render/draw_map_dust.h"

#include <math.h>

#include "render/menu_style.h"

enum {
    PUFFS = 4
};

/* The way each heading points on the screen, in MapDir order. */
static const int k_step[MAP_DIR_COUNT][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };

void draw_map_dust(SDL_Renderer *renderer, int x, int y, MapDir heading, bool walking, float time)
{
    const int dx = k_step[heading][0];
    const int dy = k_step[heading][1];
    for (int p = 0; p < PUFFS; p++) {
        /* Each puff is left behind in turn and drifts up as it goes: three pixels back for each. */
        const float age = fmodf(time * 3.0f + (float)p / (float)PUFFS, 1.0f);
        const int back = 2 + (int)(age * 11.0f);
        const int px = x - dx * back + (p % 2 == 0 ? 0 : 1);
        const int py = y - dy * back - (int)(age * 3.0f);
        const int size = age < 0.5f ? 2 : 1;
        const int alpha = walking ? (int)(200.0f * (1.0f - age)) : 0;
        menu_fill(renderer, px, py, size, size, 0xf6faff, alpha);
    }
}
