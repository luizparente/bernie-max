/*
 * draw_harpoon_steps.[ch] - The steps the Narwhal Harpoon makes (see draw_harpoon_steps.h).
 */
#include "render/draw_harpoon_steps.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/harpoon_art.h"
#include "render/lighting.h"
#include "render/wreck_art.h"

#define INK 0x0c1822

void draw_harpoon_steps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < HARPOON_MAX_STEPS; i++) {
        const HarpoonStep *step = &game->harpoon_steps.items[i];
        if (!step->active) {
            continue;
        }
        const int x = origin_x + step->col * TILE_SIZE;
        if (x < -2 * TILE_SIZE || x > view_w + TILE_SIZE) {
            continue;
        }
        if (harpoon_step_fading(step) && ((int)floorf(time * 12.0f) & 1) != 0) {
            continue;                                                                       /* about to let go: it flickers */
        }
        const bool left = step->dir < 0;
        const int y = step->row * TILE_SIZE + 2 - art_harpoon.height / 2 + 2;
        const int wall_x = left ? x : x + TILE_SIZE;                                         /* the face of the wall it is in (its point is 2 px in) */
        const int x0 = left ? wall_x - 2 : wall_x + 2 - art_harpoon.width;
        wreck_art_draw_inked(renderer, x0, y, art_harpoon.rows, art_harpoon.height, left, k_harpoon_keys, INK);
        fill_square(renderer, 0xffffff, wall_x + (left ? 0 : -1), y + 1, 1);                 /* frost where it bit */
        fill_square(renderer, 0xbff4ff, wall_x + (left ? 0 : -1), y + art_harpoon.height - 2, 1);
        lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, x + TILE_SIZE / 2, y + 2, 40);
    }
}
