/*
 * draw_hot_drips.[ch] - The falling snowmelt (see draw_hot_drips.h).
 */
#include "render/draw_hot_drips.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_icicles.h"
#include "render/draw_util.h"

#define INK     0x0e1622
#define BAM_HI  0xf8eaa4
#define BAM     0xd2b058
#define BAM_SH  0x7c5c2c
#define SNOW_HI 0xffffff
#define SNOW_SH 0xc4c8ea
#define DROP_HI 0xf0ffff
#define DROP    0x8ad0ec

void draw_hot_drips(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const IcicleField *drips = &game->hotsprings.drips;
    draw_icicle_field(renderer, drips, origin_x, view_w);
    for (int i = 0; i < MAX_ICICLES; i++) {
        const Icicle *icicle = &drips->items[i];
        if (!icicle->active) {
            continue;
        }
        const int x = origin_x + to_pixel(icicle->x);
        if (x < -16 || x > view_w + 16) {
            continue;
        }
        const int top = to_pixel(icicle->top);
        for (int k = 0; k < 9; k++) {                                   /* a broken bamboo end poking down from the gallery it hangs under, slanting */
            const int bx = x - 8 + k, by = top - 1 + k / 3;
            fill_square(renderer, INK, bx, by - 2, 1);
            fill_square(renderer, k == 3 ? BAM_SH : BAM_HI, bx, by - 1, 1);
            fill_square(renderer, k == 3 ? BAM_SH : BAM, bx, by, 1);
            fill_square(renderer, BAM_SH, bx, by + 1, 1);
            fill_square(renderer, INK, bx, by + 2, 1);
        }
        fill_row(renderer, x - 8, top, 7, SNOW_SH);                      /* snow banked over it */
        fill_row(renderer, x - 7, top - 1, 11, SNOW_HI);
        fill_row(renderer, x - 5, top - 2, 7, SNOW_HI);
        fill_row(renderer, x + 1, top, 5, SNOW_HI);
        const float t = fmodf(time * 0.9f + (float)i * 0.37f, 1.0f);    /* a bead swells, then falls */
        const int tip = top + 13;
        int floor_row = tip / TILE_SIZE;
        while (floor_row < game->map.rows && !tilemap_is_solid(&game->map, to_pixel(icicle->x) / TILE_SIZE, floor_row)) {
            floor_row++;
        }
        const int floor_y = floor_row < game->map.rows ? floor_row * TILE_SIZE : SCREEN_H;
        if (t < 0.35f) {
            fill_square(renderer, DROP, x, tip, t < 0.18f ? 1 : 2);
            fill_square(renderer, DROP_HI, x, tip, 1);
        } else {
            const float fall = (t - 0.35f) / 0.65f;
            const int y = tip + (int)(fall * fall * (float)(floor_y - tip));
            if (y < floor_y - 3) {
                fill_square(renderer, DROP_HI, x, y, 1);
                fill_square(renderer, DROP, x, y + 1, 2);
                fill_square(renderer, DROP, x, y - 2, 1);
            } else {
                fill_square(renderer, DROP_HI, x - 3, floor_y - 2, 1);
                fill_square(renderer, DROP_HI, x + 3, floor_y - 2, 1);
                fill_row(renderer, x - 2, floor_y - 1, 5, DROP);
            }
        }
    }
}
