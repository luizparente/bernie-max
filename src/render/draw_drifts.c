/*
 * draw_drifts.[ch] - Blizzard Pass's deep snow drifts (see draw_drifts.h).
 */
#include "render/draw_drifts.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define DRIFT_HEIGHT 7

/* The mound's profile: its height (px) at column u of `w` px, a smooth hump with a wind-carved lip. */
static int profile(int u, int w)
{
    const float t = ((float)u + 0.5f) / (float)w;
    const float hump = sinf(t * 3.14159265f);
    return (int)floorf(hump * (float)DRIFT_HEIGHT * (0.85f + 0.15f * sinf(t * 9.0f)) + 0.5f);
}

void draw_drifts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_DRIFTS; i++) {
        const Drift *drift = &game->pass.drifts.items[i];
        if (!drift->active) {
            continue;
        }
        const int x0 = origin_x + drift->col * TILE_SIZE;
        const int w = drift->cols * TILE_SIZE;
        if (x0 > view_w + 4 || x0 + w < -4) {
            continue;
        }
        const int floor_y = drift->row * TILE_SIZE;
        for (int u = 0; u < w; u++) {
            const int h = profile(u, w);
            const int next = profile(mini(u + 1, w - 1), w);
            for (int k = 0; k < h; k++) {
                const int depth = h - 1 - k;                                         /* 0 at the surface */
                uint32_t rgb = depth == 0 ? (next < h ? 0xffffff : 0xe8f1ff) : (depth < 3 ? 0xc3d5f5 : (depth < 5 ? 0x93acdc : 0x6f88c0));
                if (depth > 1 && hash2(u / 2, k, 0xd41fu + (uint32_t)i) % 7u == 0) {
                    rgb = rgb_mix(rgb, 0xffffff, 90);
                }
                fill_square(renderer, rgb, x0 + u, floor_y - 1 - k, 1);
            }
            if (h > 0) {
                fill_square(renderer, 0x2a3a72, x0 + u, floor_y - 1 - h, 1);          /* the outline along the top */
            }
        }
        const int spark = (int)floorf(time * 2.0f + (float)i * 3.0f) % 5;              /* a glint wanders across it */
        fill_square(renderer, 0xffffff, x0 + (w * (spark + 1)) / 7, floor_y - 1 - profile((w * (spark + 1)) / 7, w), 1);
    }
}
