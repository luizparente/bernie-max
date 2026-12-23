/*
 * draw_hot_stilts.[ch] - What holds the decks up (see draw_hot_stilts.h).
 */
#include "render/draw_hot_stilts.h"

#include "core/config.h"
#include "render/draw_util.h"

#define INK     0x0e1622
#define RED_HI  0xe86848
#define RED     0xa82c30
#define RED_SH  0x6c1c30
#define FOOT_HI 0x9c8cac
#define FOOT    0x584870

/* The row where a post under (col, row) finds footing: the first solid tile below, or the foot of the screen. */
static int footing(const TileMap *map, int col, int row)
{
    for (int r = row + 1; r < map->rows; r++) {
        if (tilemap_is_solid(map, col, r)) {
            return r;
        }
    }
    return map->rows;
}

static void post(SDL_Renderer *renderer, int x, int top, int bottom, bool footed)
{
    for (int y = top; y < bottom; y++) {
        fill_square(renderer, INK, x - 3, y, 1);
        fill_square(renderer, RED_SH, x - 2, y, 1);
        fill_square(renderer, RED, x - 1, y, 2);
        fill_square(renderer, RED_HI, x + 1, y, 1);
        fill_square(renderer, INK, x + 2, y, 1);
    }
    if (footed) {                                                       /* a stone shoe on the ground */
        fill_row(renderer, x - 4, bottom - 3, 8, FOOT_HI);
        fill_row(renderer, x - 4, bottom - 2, 8, FOOT);
        fill_row(renderer, x - 4, bottom - 1, 8, FOOT);
        fill_square(renderer, INK, x - 5, bottom - 2, 1);
        fill_square(renderer, INK, x + 4, bottom - 2, 1);
    }
}

static void brace(SDL_Renderer *renderer, int x0, int x1, int top)
{
    const int w = x1 - x0;
    for (int k = 3; k < w - 3; k++) {
        const int y = top + 3 + k * 10 / w;
        fill_square(renderer, INK, x0 + k, y - 1, 1);
        fill_square(renderer, RED_HI, x0 + k, y, 1);
        fill_square(renderer, RED, x0 + k, y + 1, 1);
        fill_square(renderer, RED_SH, x0 + k, y + 2, 1);
        fill_square(renderer, INK, x0 + k, y + 3, 1);
    }
}

void draw_hot_stilts(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w)
{
    const TileMap *map = &game->map;
    for (int row = 0; row < map->rows; row++) {
        for (int col = 0; col < map->cols; col++) {
            if (tilemap_get(map, col, row) != TILE_SHELF) {
                continue;
            }
            const bool first = col == 0 || tilemap_get(map, col - 1, row) != TILE_SHELF;
            const bool last = tilemap_get(map, col + 1, row) != TILE_SHELF;
            int from = col;
            while (from > 0 && tilemap_get(map, from - 1, row) == TILE_SHELF) {
                from--;
            }
            const bool here = first || last || (col - from) % 3 == 0;
            const int x = origin_x + col * TILE_SIZE + (first ? 4 : (last ? TILE_SIZE - 4 : TILE_SIZE / 2));
            if (!here || x < -48 || x > view_w + 48) {
                continue;
            }
            const int bed = footing(map, col, row);
            post(renderer, x, row * TILE_SIZE + 6, bed * TILE_SIZE, bed < map->rows);
            if (!last) {
                brace(renderer, x, x + (first ? 3 : 2) * TILE_SIZE - (first ? 4 : 8), row * TILE_SIZE + 4);
            }
        }
    }
}
