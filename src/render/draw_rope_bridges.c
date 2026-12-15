/*
 * draw_rope_bridges.[ch] - Blizzard Pass's rope bridges (see draw_rope_bridges.h).
 */
#include "render/draw_rope_bridges.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/pass_tiles.h"

#define INK        0x1c1226
#define PLANK      0x8a5e3c
#define PLANK_LIT  0xc08c5c
#define PLANK_DARK 0x4e3224
#define ROPE       0xc9b48a
#define ROPE_DARK  0x7a6444
#define POST       0x5a4030
#define SNOW       0xf6faff

/* The swing of the walkway at px `u` of a span `w` wide: sags toward the middle and sways with the wind, whole pixels, at most one off the floor. */
static int sway_of(int u, int w, float time, int salt)
{
    const float t = ((float)u + 0.5f) / (float)w;
    return (int)floorf(sinf(time * 1.7f + (float)salt * 0.7f + t * 5.0f) * 0.9f * sinf(t * 3.14159265f) + 0.5f);
}

void draw_rope_bridges(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    const TileMap *map = &game->map;
    const int first_col = (-origin_x) / TILE_SIZE - 1;
    const int last_col = (view_w - origin_x) / TILE_SIZE + 1;
    const int start = first_col < 0 ? 0 : first_col;
    for (int row = 0; row < map->rows; row++) {
        for (int col = start; col <= last_col && col < map->cols; col++) {
            int first;
            int last;
            if (tilemap_get(map, col, row) != TILE_SHELF || !pass_shelf_is_bridge(map, col, row, &first, &last) || col != (first > start ? first : start)) {
                continue;                                                    /* one bridge at a time: from its first plank, or from the first one on screen when it began off it (a long one) */
            }
            const int x0 = origin_x + first * TILE_SIZE;
            const int w = (last - first + 1) * TILE_SIZE;
            const int y0 = row * TILE_SIZE;
            const int u_from = first < start ? (start - first) * TILE_SIZE : 0;                 /* only the boards that can be seen: a bridge may be longer than the screen */
            const int u_to = (last + 1 > last_col + 1 ? last_col + 1 - first : last - first + 1) * TILE_SIZE;
            for (int u = u_from; u < u_to; u++) {
                const int sway = sway_of(u, w, time, first);
                const bool gap = u % 5 == 4;                                  /* the planks, a dark crack between each */
                fill_square(renderer, gap ? PLANK_DARK : (u % 5 < 2 ? PLANK_LIT : PLANK), x0 + u, y0 + 1 + sway, 1);
                fill_square(renderer, gap ? INK : PLANK, x0 + u, y0 + 2 + sway, 1);
                fill_square(renderer, INK, x0 + u, y0 + 3 + sway, 1);
                fill_square(renderer, INK, x0 + u, y0 + sway, 1);
                if (u % 11 == 3) {
                    fill_square(renderer, SNOW, x0 + u, y0 + sway, 1);       /* a little snow riding on the boards */
                    fill_square(renderer, SNOW, x0 + u + 1, y0 + sway, 1);
                }
                const int hang = 2 + (u % 8 < 4 ? u % 8 : 8 - u % 8) / 2;     /* the hand-rope: a drooping curve above, in front... */
                fill_square(renderer, u % 3 == 0 ? ROPE : ROPE_DARK, x0 + u, y0 - 9 + hang / 2 + sway / 2, 1);
                if (u % 12 == 6) {                                            /* ...with a rope down to each fourth plank */
                    fill_square(renderer, ROPE_DARK, x0 + u, y0 - 8 + sway, 1);
                    fill_square(renderer, ROPE_DARK, x0 + u, y0 - 7 + sway, 1);
                    fill_square(renderer, ROPE_DARK, x0 + u, y0 - 6 + sway, 1);
                }
            }
            for (int side = 0; side < 2; side++) {                              /* a post at each end, capped with snow */
                const int px = side == 0 ? x0 - 2 : x0 + w;
                for (int k = 0; k < 11; k++) {
                    fill_square(renderer, k == 0 ? SNOW : (side == 0 ? POST : 0x3a281e), px, y0 - 9 + k, 1);
                    fill_square(renderer, k == 0 ? SNOW : POST, px + 1, y0 - 9 + k, 1);
                }
                fill_square(renderer, INK, px - 1, y0 - 9, 1);
            }
        }
    }
}
