/*
 * draw_night_aurora.c - See draw_night_aurora.h.
 */
#include "render/draw_night_aurora.h"

#include <math.h>
#include <stdint.h>

#include "core/mathutil.h"
#include "render/draw_layer.h"
#include "render/paint.h"

typedef struct Curtain {
    float hem, tall;            /* where its bright lower edge hangs, and how high its light climbs */
    float fold, speed, phase;   /* the shape of its folds and how they travel */
    float strength;
} Curtain;

static float noise(float x, uint32_t seed)
{
    const int i = (int)floorf(x);
    const float f = x - (float)i, s = f * f * (3.0f - 2.0f * f);
    const float a = (float)(hash2(i, 0, seed) & 255u), b = (float)(hash2(i + 1, 0, seed) & 255u);
    return (a + (b - a) * s) / 255.0f;
}

static void curtain(SDL_Renderer *renderer, const Curtain *c, int view_w, int scroll, float time, uint32_t seed)
{
    for (int x = 0; x < view_w; x++) {
        const float at = (float)(x + scroll / 16);
        const float hem = c->hem + sinf(at * c->fold + time * c->speed + c->phase) * 13.0f + sinf(at * c->fold * 2.6f - time * c->speed * 0.7f) * 6.0f;
        const float tall = c->tall * (0.6f + 0.7f * noise((at + time * 4.0f) / 41.0f, seed));
        const float ray = 0.34f + 0.46f * noise((at + time * 7.0f) / 4.5f, seed + 1u) + 0.34f * noise((at - time * 11.0f) / 13.0f, seed + 2u);
        const float here = clampf(noise((at - time * 3.0f) / 90.0f, seed + 3u) * 2.2f - 0.35f, 0.0f, 1.0f) * c->strength;        /* it comes and goes along its length */
        if (here <= 0.02f) {
            continue;
        }
        for (int up = -5; up < (int)tall; up++) {
            const int y = (int)hem - up;
            if (y < 0) {
                break;
            }
            const float u = (float)up / tall;
            float v = up < 0 ? (1.0f + (float)up / 5.0f) * 0.4f : powf(1.0f - u, 1.6f) * ray;
            if (up >= 0 && up < 3) {
                v = v * 1.5f + 0.25f;                                   /* the bright hem */
            }
            const int level = dither_banded(clampf(v * here, 0.0f, 1.0f) * 6.0f, x, y, 0.7f);
            if (level <= 0) {
                continue;
            }
            const uint32_t rgb = up < 2 && level >= 4 ? 0x9cffd0u : (u < 0.22f ? 0x2ce890u : (u < 0.45f ? 0x18c0a8u : (u < 0.68f ? 0x3068c8u : 0x7a38b8u)));
            draw_layer_add(renderer, x, y, rgb, level * 34);
        }
    }
}

void draw_night_aurora(SDL_Renderer *renderer, int view_w, int scroll, float time)
{
    static const Curtain k_curtains[3] = {
        { 46.0f, 46.0f, 0.021f, 0.35f, 0.0f, 0.62f }, { 82.0f, 70.0f, 0.014f, -0.24f, 2.4f, 1.0f }, { 116.0f, 44.0f, 0.027f, 0.19f, 4.1f, 0.55f },
    };
    for (int i = 0; i < 3; i++) {
        curtain(renderer, &k_curtains[i], view_w, scroll, time, 0x61u + (uint32_t)i * 17u);
    }
}
