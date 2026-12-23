/*
 * draw_hot_front.[ch] - The springs' foreground (see draw_hot_front.h).
 */
#include "render/draw_hot_front.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/hot_puff.h"
#include "render/lighting.h"
#include "render/paint.h"

#define DARK     0x141028
#define DARK_LIT 0x342850
#define DARK_SN  0x7c74a4

#define SPACING  430                /* one clump every this many px of the front plane */

static void rock(SDL_Renderer *renderer, int cx, int half, int tall)
{
    for (int dx = -half; dx <= half; dx++) {
        const float t = (float)dx / (float)half;
        const float peaks = maxf(maxf(1.0f - fabsf(t + 0.4f) * 1.8f, 1.0f - fabsf(t - 0.35f) * 1.6f), (1.0f - fabsf(t)) * 0.55f);      /* broken points */
        const int high = (int)lroundf((float)tall * clampf(peaks, 0.0f, 1.0f)) + (int)(hash2((dx + half) / 3, half, 0x3007u) % 2u);
        for (int k = 0; k < high; k++) {
            fill_square(renderer, k >= high - 1 ? (dx > -half / 3 ? DARK_SN : DARK_LIT) : (k >= high - 3 && dx > 0 ? DARK_LIT : DARK), cx + dx, SCREEN_H - 1 - k, 1);
        }
    }
}

void draw_hot_front(SDL_Renderer *renderer, const SpriteSheet *sheet, int camera_px, int view_w, float time)
{
    (void)sheet;
    const int scroll = camera_px * 130 / 100;
    for (int n = scroll / SPACING - 1; n <= (scroll + view_w) / SPACING + 1; n++) {
        if (n < 0) {
            continue;
        }
        const uint32_t h = hash2(n, 7, 0xf407u);
        const int x = n * SPACING - scroll + (int)(h % 90u);
        rock(renderer, x + 40, 20 + (int)((h >> 4) % 10u), 10 + (int)((h >> 9) % 6u));
    }
    for (int k = 0; k < view_w / 52 + 2; k++) {                          /* wisps drifting along the foot */
        const int span = view_w + 80;
        const int x = ((k * 57 + (int)(time * (7.0f + (float)(k % 3) * 3.0f)) - scroll / 2) % span + span) % span - 40;
        hot_puff(renderer, x, SCREEN_H - 4 - (int)(hash2(k, 1, 0x3157u) % 9u), 12.0f + (float)(hash2(k, 2, 0x3157u) % 8u), 0.38f, 0.5f, &k_hot_haze, (uint32_t)k);
    }
    for (int k = 0; k < view_w / 22; k++) {
        const uint32_t h = hash2(k, 11, 0xd207u);
        const float t = fmodf(time * (0.10f + (float)(h % 50u) / 600.0f) + (float)((h >> 6) % 100u) / 100.0f, 1.0f);
        const int span = view_w + 16;
        const int x = ((int)((h >> 13) % (uint32_t)span) - scroll / 3 % span + span) % span - 8 + (int)lroundf(sinf(t * 9.0f + (float)k) * 3.0f);
        if (k % 2 == 0) {                                               /* a bubble of vapour rising */
            const int y = SCREEN_H - (int)(t * 90.0f);
            fill_square(renderer, t < 0.6f ? 0xfff4f0 : 0xd8b8d0, x, y, 1);
            if (k % 4 == 0 && t < 0.7f) {
                fill_square(renderer, 0xd8b8d0, x + 1, y + 1, 1);
            }
        } else {                                                        /* a flake coming down, melting to a drop */
            const int y = (int)(t * 172.0f);
            if (t < 0.7f) {
                fill_square(renderer, 0xffffff, x, y, 1);
                if (k % 4 == 1) {
                    fill_square(renderer, 0xd8d8f4, x - 1, y, 1);
                    fill_square(renderer, 0xd8d8f4, x + 1, y, 1);
                    fill_square(renderer, 0xd8d8f4, x, y - 1, 1);
                    fill_square(renderer, 0xd8d8f4, x, y + 1, 1);
                }
            } else {
                fill_square(renderer, 0xa8d8ec, x, y, 1);
                fill_square(renderer, 0xa8d8ec, x, y - 1, 1);
            }
        }
    }
}
