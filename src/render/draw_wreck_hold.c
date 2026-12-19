/*
 * draw_wreck_hold.[ch] - The Icebound Wreck's dark hold (see draw_wreck_hold.h).
 */
#include "render/draw_wreck_hold.h"

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "world/level_builder.h"

#define HOLD_DARK  0x0c1822
#define HOLD_RIB   0x16283a
#define HOLD_DRIP  0x2c5a78

void draw_wreck_hold(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    if (!game->wreck.present) {
        return;
    }
    const WreckLayout *lay = &game->wreck.layout;
    const int lid_row = BASE_SURFACE_ROW - WRECK_LID_ELEVATION;
    const int first = lay->hold_first > 0 ? lay->hold_first : 0;
    const int last = lay->hold_last;
    for (int col = first; col <= last && col < game->map.cols; col++) {
        const int x = origin_x + col * TILE_SIZE;
        if (x < -TILE_SIZE || x > view_w) {
            continue;
        }
        if (!tilemap_is_solid(&game->map, col, lid_row) || tilemap_is_solid(&game->map, col, lid_row + 1)) {
            continue;                                                   /* a hatch (no lid), or solid all the way down: no cavity */
        }
        for (int row = lid_row + 1; row < game->map.rows && !tilemap_is_solid(&game->map, col, row); row++) {
            for (int py = 0; py < TILE_SIZE; py++) {
                fill_row(renderer, x, row * TILE_SIZE + py, TILE_SIZE, py == 15 ? HOLD_RIB : HOLD_DARK);      /* a rib of old planking at the foot of each tile */
            }
            if (hash2(col, row, 0x401du) % 9u == 0) {
                fill_square(renderer, HOLD_DRIP, x + 5, row * TILE_SIZE + 3, 1);                              /* a frozen drip */
                fill_square(renderer, HOLD_DRIP, x + 5, row * TILE_SIZE + 4, 1);
            }
        }
    }
}
