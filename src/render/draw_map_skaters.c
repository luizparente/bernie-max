#include "render/draw_map_skaters.h"

#include <math.h>

#include "render/map_land.h"
#include "render/menu_style.h"

enum {
    TRAIL = 12                  /* scratches left behind each skater */
};

#define SCRATCH     0xb4d8f4u
#define SPEED       0.55f       /* radians a second round the figure of eight */

/* Where a skater is on the lake `t` radians into the figure of eight; the second one is a half-turn behind. */
static void lake_point(int offset_x, float t, int *x, int *y)
{
    *x = offset_x + MAP_LAKE_X + (int)lroundf(0.74f * (float)MAP_LAKE_RX * sinf(t));
    *y = MAP_LAKE_Y + 1 + (int)lroundf(0.5f * (float)MAP_LAKE_RY * sinf(2.0f * t));
}

static void draw_skater(SDL_Renderer *renderer, int x, int y, int dir, int stride, bool penguin)
{
    menu_fill(renderer, x - 2, y, 5, 1, 0x4a62a8, 90);                          /* shadow on the ice */
    menu_fill(renderer, x - 1, y - 1, 3, 1, 0xdcefff, 255);                      /* blades */
    menu_fill(renderer, x - 1 + stride * dir, y - 2, 1, 1, 0x3b2a1c, 255);       /* the lifted leg */
    if (penguin) {
        menu_fill(renderer, x - 1, y - 6, 3, 4, 0x1a1f3c, 255);
        menu_fill(renderer, x, y - 5, 1, 3, 0xffffff, 255);
        menu_fill(renderer, x + dir, y - 5, 1, 1, 0xff9a2e, 255);
        menu_fill(renderer, x - 2 * dir, y - 4, 1, 2, 0x1a1f3c, 255);            /* an arm out for balance */
    } else {
        menu_fill(renderer, x - 1, y - 5, 3, 3, 0x3a6fd0, 255);                  /* a blue coat */
        menu_fill(renderer, x - 1, y - 7, 3, 2, 0xf4c9a0, 255);
        menu_fill(renderer, x - 1, y - 8, 3, 1, 0xd62a3c, 255);
        menu_fill(renderer, x - dir, y - 9, 1, 1, 0xffffff, 255);
        menu_fill(renderer, x - 2 * dir, y - 5, 1, 1, 0xf4c9a0, 255);
    }
}

void draw_map_skaters(SDL_Renderer *renderer, int offset_x, float time)
{
    for (int s = 0; s < 2; s++) {
        const float t = time * SPEED + (float)s * 3.1415927f;
        for (int k = TRAIL; k >= 1; k--) {
            int x;
            int y;
            lake_point(offset_x, t - (float)k * 0.07f, &x, &y);
            menu_fill(renderer, x - 1, y, 2, 1, SCRATCH, 220 - 17 * k);
        }
        int x;
        int y;
        lake_point(offset_x, t, &x, &y);
        const int dir = cosf(t) >= 0.0f ? 1 : -1;
        draw_skater(renderer, x, y, dir, ((int)(time * 2.2f) + s) & 1, s == 1);
    }
}
