/*
 * draw_sleds.[ch] - Blizzard Pass's wrecked sleds (see draw_sleds.h).
 */
#include "render/draw_sleds.h"

#include "core/config.h"
#include "render/draw_util.h"

#define INK        0x1c1226
#define WOOD       0x7a4e3c
#define WOOD_LIT   0xb07a58
#define WOOD_DARK  0x4a2e2a
#define RED        0x9c3a40
#define RED_LIT    0xd0605e
#define IRON       0x6a7494
#define SNOW       0xf6faff
#define SNOW_SHADE 0xb9cdee

void draw_sleds(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < game->pass.avalanche.sled_count; i++) {
        const Sled *sled = &game->pass.avalanche.sleds[i];
        const int x0 = origin_x + sled->col * TILE_SIZE;
        const int w = sled->cols * TILE_SIZE;
        if (x0 > view_w + 4 || x0 + w < -4) {
            continue;
        }
        int row = 0;
        for (int r = 0; r < game->map.rows; r++) {                      /* its top is the first rock under the sky in its column */
            if (tilemap_get(&game->map, sled->col, r) == TILE_ROCK) {
                row = r;
                break;
            }
        }
        const int top = row * TILE_SIZE;
        /* A runner of iron curling up at the front; the body a slanted plank box with a broken side; a dark gap under the seat. */
        for (int x = 0; x < w; x++) {
            const int lift = x > w - 6 ? (x - (w - 6)) / 2 : 0;
            const int body_top = top + 3 + (x < 5 ? (5 - x) / 2 : 0);
            for (int y = body_top; y < top + TILE_SIZE - 2; y++) {
                const bool plank_gap = (y - body_top) % 5 == 4;
                fill_square(renderer, plank_gap ? WOOD_DARK : (y == body_top ? WOOD_LIT : (x > w - 10 ? RED : WOOD)), x0 + x, y, 1);
            }
            fill_square(renderer, INK, x0 + x, body_top - 1, 1);
            fill_square(renderer, IRON, x0 + x, top + TILE_SIZE - 2 - lift, 1);
            fill_square(renderer, INK, x0 + x, top + TILE_SIZE - 1 - lift, 1);
        }
        for (int x = 3; x < w - 9; x++) {                                  /* the seat's drift of snow */
            const int h = 2 + (x * 7 % 5 == 0 ? 1 : 0);
            for (int k = 0; k < h; k++) {
                fill_square(renderer, k == h - 1 ? SNOW : SNOW_SHADE, x0 + x, top + 2 - k + 1, 1);
            }
        }
        fill_square(renderer, RED_LIT, x0 + w - 8, top + 5, 1);
        fill_row(renderer, x0 + 2, top + 8, 5, INK);                       /* a split plank */
        fill_square(renderer, INK, x0, top + 4, 1);
    }
}
