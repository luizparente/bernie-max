/*
 * draw_night_peaks.c - See draw_night_peaks.h.
 */
#include "render/draw_night_peaks.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

/* The peak that stands highest over world column `wx`: its summit's column and the height of the ground there. */
static float ridge(int wx, int tall, int apart, uint32_t seed, int *summit, float *crest)
{
    float best = (float)tall * 0.18f;
    *summit = wx;
    *crest = best;
    const int cell = (int)floorf((float)wx / (float)apart);
    for (int k = cell - 2; k <= cell + 2; k++) {
        const uint32_t h = hash2(k, 3, seed);
        const int peak = k * apart + (int)(h % (uint32_t)apart);
        const float high = (float)tall * (0.55f + (float)((h >> 8) % 46u) / 100.0f), steep = 0.62f + (float)((h >> 16) % 40u) / 100.0f;
        const float here = high - (float)(wx > peak ? wx - peak : peak - wx) * steep;
        if (here > best) {
            best = here;
            *summit = peak;
            *crest = high;
        }
    }
    return best;
}

void draw_night_peaks(SDL_Renderer *renderer, int view_w, int off, int base, int tall, int apart, const PeakLook *look, uint32_t seed)
{
    if (look == NULL || apart < 1) {
        return;
    }
    for (int x = 0; x < view_w; x++) {
        const int wx = x + off;
        int summit = 0;
        float crest = 0.0f;
        const float jag = (float)(hash2(wx / 3, 1, seed) % 3u) + (float)(hash2(wx / 9, 2, seed) % 4u);
        const float high = ridge(wx, tall, apart, seed, &summit, &crest) + jag;
        const int top = base - (int)high;
        const bool lit = wx < summit + (int)(hash2(wx / 5, 4, seed) % 4u) - 2;                  /* the moon is up to the right... of the ridge line */
        const float snowline = crest * 0.52f + (float)(hash2(wx / 4, 5, seed) % 9u) - (float)(hash2(wx / 2, 6, seed) % 5u);
        for (int y = top; y < SCREEN_H; y++) {
            const float height = (float)(base - y);
            const bool gully = hash2((wx + y / 2) / 3, y / 7, seed + 7u) % 7u == 0u;
            const bool snowy = height > snowline - (gully ? 9.0f : 0.0f);
            uint32_t colour = snowy ? (lit ? look->snow : look->snow_lit) : (lit ? look->rock : look->rock_lit);
            if (y == top) {
                colour = look->snow_lit;
            }
            fill_square(renderer, colour, x, y, 1);
        }
    }
}
