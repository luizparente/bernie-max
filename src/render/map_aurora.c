#include "render/map_aurora.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/paint.h"

#define CURTAINS 3
#define LEVEL_COUNT 4               /* 0 (nothing) .. 3 */

static const uint32_t k_curtain_colour[CURTAINS] = { 0x62ffb4, 0x44e4ff, 0xa87cff };
static const int k_level_alpha[LEVEL_COUNT] = { 0, 20, 38, 58 };

int map_aurora_period(int view_w)
{
    const int step = MAP_AURORA_PERIOD_STEP;
    return (view_w + step - 1) / step * step;
}

void map_aurora_paint(SDL_Surface *surface, int view_w)
{
    const int period = map_aurora_period(view_w);
    for (int x = 0; x < 2 * period; x++) {
        const float phase = 6.2831853f * (float)(x % period) / (float)period;     /* the same every period */
        for (int c = 0; c < CURTAINS; c++) {
            const float fc = (float)c;
            /* Where the hem of this curtain runs along the sky, and how deep the curtain hangs. */
            const float hem = (float)MAP_AURORA_H * (0.26f + 0.13f * fc) +
                              9.0f * sinf((2.0f + fc) * phase + fc * 1.9f) +
                              4.5f * sinf((5.0f + 2.0f * fc) * phase + fc * 0.7f);
            const float depth = 30.0f + 14.0f * sinf(3.0f * phase + fc) + 8.0f * fc;
            /* Rays: some columns burn brighter, in pairs of pixels. */
            const float ray = 0.55f + 0.45f * (float)(hash2((x % period) / 2, c, 0xa0aau) & 255u) / 255.0f;
            for (int y = 0; y < MAP_AURORA_H; y++) {
                const float d = (float)y - hem;
                const float edge = clampf((d + 2.0f) / 3.0f, 0.0f, 1.0f);       /* a soft top */
                const float body = 1.0f - clampf(d / depth, 0.0f, 1.0f);
                const float strength = edge * body * body * ray;
                const int level = clampi(dither_level(strength * 3.3f, x, y), 0, LEVEL_COUNT - 1);
                int alpha_there = 0;
                uint32_t rgb_there;
                paint_get(surface, x, y, &rgb_there, &alpha_there);
                if (k_level_alpha[level] > alpha_there) {
                    /* The hem is the brightest, whitest part of it. */
                    const uint32_t rgb = d < 3.0f ? rgb_mix(k_curtain_colour[c], 0xffffff, 90)
                                                  : k_curtain_colour[c];
                    paint_put(surface, x, y, rgb, k_level_alpha[level]);
                }
            }
        }
    }
}
