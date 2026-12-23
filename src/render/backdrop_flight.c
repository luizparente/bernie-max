/*
 * backdrop_flight.[ch] - See backdrop_flight.h.
 */
#include "render/backdrop_flight.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_layer.h"
#include "render/draw_moon.h"
#include "render/draw_night_aurora.h"
#include "render/draw_night_peaks.h"
#include "render/draw_night_village.h"
#include "render/draw_util.h"
#include "render/paint.h"

static void sky(SDL_Renderer *renderer, int view_w)
{
    static const uint32_t k_sky[9] = { 0x07081e, 0x0b0d2c, 0x10143c, 0x161c4e, 0x1d2660, 0x273272, 0x344284, 0x465696, 0x5a6ca8 };
    for (int y = 0; y < SCREEN_H; y++) {
        const float v = (float)y / (float)SCREEN_H * 9.0f;
        for (int x = 0; x < view_w; x++) {
            fill_square(renderer, k_sky[mini(dither_banded(v, x, y, 0.55f), 8)], x, y, 1);
        }
    }
}

/* Stars of three sizes, twinkling, and the faint band of the milky way; now and then one falls. */
static void stars(SDL_Renderer *renderer, int view_w, int scroll, float time)
{
    for (int i = 0; i < 260; i++) {
        const uint32_t h = hash2(i, 1, 0x17u);
        const int x = (int)((h + (uint32_t)(65536 - scroll / 40)) % (uint32_t)view_w);
        const int y = i < 150 ? (int)((h >> 9) % 150u) : 8 + x * 70 / view_w + (int)((h >> 9) % 26u) - (int)((h >> 17) % 13u);
        const float twinkle = sinf(time * (1.5f + (float)(h % 7u) * 0.3f) + (float)(h % 628u) / 100.0f);
        if (i < 150 && i % 17 == 0) {                               /* a bright one, with its cross of light */
            const int arm = twinkle > 0.3f ? 3 : 2;
            fill_row(renderer, x - arm, y, 2 * arm + 1, 0x8ca0e0);
            for (int k = -arm; k <= arm; k++) {
                fill_square(renderer, 0x8ca0e0, x, y + k, 1);
            }
            fill_row(renderer, x - 1, y, 3, 0xfff4c8);
            fill_square(renderer, 0xffffff, x, y, 1);
        } else if (twinkle > -0.6f) {
            fill_square(renderer, i >= 150 ? 0x6c7cb8 : (i % 5 == 0 ? 0xfff0b8 : (i % 3 == 0 ? 0xffffff : 0xa8b8e8)), x, y, 1);
        }
    }
    const float fall = fmodf(time, 6.5f);
    if (fall < 0.8f) {
        const int which = (int)(time / 6.5f);
        const int x = 40 + (int)(hash2(which, 2, 0x18u) % (uint32_t)(view_w > 80 ? view_w - 80 : 1)) - (int)(fall * 150.0f), y = 12 + (int)(hash2(which, 3, 0x18u) % 50u) + (int)(fall * 62.0f);
        for (int k = 0; k < 16; k++) {
            if (k < 10 || k % 2 == 0) {
                fill_square(renderer, k < 2 ? 0xffffff : (k < 7 ? 0xd8e4ff : 0x7c8cc8), x + k * 2, y - k * 5 / 6, k < 2 ? 2 : 1);
            }
        }
    }
}

/* Snow drifting down past everything. */
static void snowfall(SDL_Renderer *renderer, int view_w, int scroll, float time)
{
    for (int i = 0; i < 90; i++) {
        const uint32_t h = hash2(i, 5, 0x19u);
        const int depth = i % 3;
        const float fall = time * (9.0f + 7.0f * (float)depth) + (float)(h % 997u), sway = sinf(time * 1.3f + (float)i) * 3.0f;
        const int span = view_w + 16;
        const int x = (((int)(h >> 8) % span) - (scroll * (depth + 1) / 6) % span - (int)(time * 6.0f) % span + (int)sway + 2 * span) % span - 8;
        const int y = (int)fmodf(fall, (float)(SCREEN_H + 6)) - 3;
        fill_square(renderer, depth == 2 ? 0xffffff : (depth == 1 ? 0xc0ccf0 : 0x8494c8), x, y, depth == 2 ? 2 : 1);
    }
}

void draw_flight_backdrop(SDL_Renderer *renderer, int camera, int view_w, float time)
{
    static const PeakLook k_far = { 0x3c4a8c, 0x2e3a76, 0x8c9cd8, 0x5868a8 }, k_near = { 0x2a3470, 0x1e2658, 0xb8c8f4, 0x6c7cc0 };
    draw_layer_begin(view_w);
    sky(renderer, view_w);
    stars(renderer, view_w, camera, time);
    draw_night_aurora(renderer, view_w, camera, time);
    draw_moon(renderer, view_w * 2 / 3, 66, 38, &k_moon_warm);          /* the great moon they fly across */
    draw_night_peaks(renderer, view_w, camera / 16, 178, 58, 74, &k_far, 0x71u);
    draw_night_peaks(renderer, view_w, camera / 10, 186, 46, 96, &k_near, 0x93u);
    draw_night_village(renderer, view_w, camera, time);
    snowfall(renderer, view_w, camera, time);
    draw_layer_end(renderer);
}
