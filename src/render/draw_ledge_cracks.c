/*
 * draw_ledge_cracks.[ch] - The cracks in Blizzard Pass's crumbling ledges (see draw_ledge_cracks.h).
 */
#include "render/draw_ledge_cracks.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define CRACK_LIT  0xffffff
#define CRACK_DARK 0x23407e

void draw_ledge_cracks(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    (void)time;
    for (int i = 0; i < game->thin_ice.count; i++) {
        const ThinPatch *patch = &game->thin_ice.items[i];
        const float progress = thin_ice_progress(patch);
        const int x0 = origin_x + patch->col * TILE_SIZE;
        const int w = patch->cols * TILE_SIZE;
        if (patch->broken || progress <= 0.0f || x0 > view_w || x0 + w < 0) {
            continue;
        }
        int row = -1;                                                              /* the row of its ice */
        for (int r = 0; r < game->map.rows && row < 0; r++) {
            row = tilemap_get(&game->map, patch->col, r) == TILE_THIN_ICE ? r : row;
        }
        if (row < 0) {
            continue;
        }
        const int y0 = row * TILE_SIZE;
        const int origin = (patch->origin_col >= 0 ? patch->origin_col - patch->col : patch->cols / 2) * TILE_SIZE + TILE_SIZE / 2;
        const int cracks = 3 + patch->cols * 2;
        for (int k = 0; k < cracks; k++) {
            const uint32_t h = hash2(patch->col, k, 0xc4a2u);
            if ((float)(h % 100u) / 100.0f > progress * 1.25f) {                   /* more of them open as the seconds go */
                continue;
            }
            int x = clampi(origin + (int)(h >> 8) % (w / 2 + 1) - w / 4, 1, w - 2);
            int y = 0;
            const int length = 5 + (int)(h >> 16) % 8;
            for (int step = 0; step < length && y < TILE_SIZE - 1; step++) {         /* a jagged line down from the top, shifting sideways */
                fill_square(renderer, step % 3 == 0 ? CRACK_LIT : CRACK_DARK, x0 + x, y0 + y, 1);
                fill_square(renderer, CRACK_LIT, x0 + x + 1, y0 + y, 1);
                y++;
                x = clampi(x + ((h >> (step % 12)) & 1u ? 1 : -1) * ((step & 1) ? 1 : 0), 1, w - 2);
            }
        }
        if (progress > 0.7f) {                                                      /* near the end: chips fall from the edges */
            for (int c = 0; c < 4; c++) {
                const int drop = (int)((progress - 0.7f) * 40.0f) + c;
                fill_square(renderer, CRACK_LIT, x0 + 2 + c * (w - 5) / 3, y0 + TILE_SIZE - 1 + drop, 1);
            }
        }
    }
}
