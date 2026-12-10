/*
 * backdrop_aurora.[ch] - The northern lights (see backdrop_aurora.h).
 */
#include "render/backdrop_aurora.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/backdrop_parts.h"
#include "render/paint.h"

#define AURORA_H BACKDROP_AURORA_H
#define AURORA_SLICE 4

SDL_Texture *backdrop_aurora_make(SDL_Renderer *renderer, int width)
{
    SDL_Surface *s = paint_surface(width, AURORA_H);
    if (s == NULL) {
        return NULL;
    }
    static const uint32_t k_green = 0x42ffae;
    static const uint32_t k_teal = 0x2fcfe0;
    static const uint32_t k_violet = 0x8a62ff;

    for (int x = 0; x < width; x++) {
        const float fx = (float)x;
        /* Curtain height varies slowly across; the rays vary quickly. */
        const float envelope = 0.55f + 0.30f * sinf(fx * 0.017f + 0.8f) +
                               0.15f * sinf(fx * 0.049f + 2.1f);
        const float ray = 0.6f + 0.4f * (float)(hash2(x / 2, 0, 0xa0u) % 100u) /
                                     100.0f;
        const float reach = (float)AURORA_H * envelope * ray;
        for (int y = 0; y < AURORA_H; y++) {
            const float up = (float)(AURORA_H - 1 - y);    /* from the bottom */
            float v = 1.0f - up / reach;
            if (v <= 0.0f) {
                continue;
            }
            v = powf(v, 1.35f);
            v *= backdrop_smooth(up / 5.0f);                        /* crisp-ish hem */
            const int level = dither_level(v * 4.0f, x, y);
            if (level <= 0) {
                continue;
            }
            uint32_t rgb = v > 0.5f ? rgb_mix(k_teal, k_green, (int)((v - 0.5f) * 512.0f))
                                    : rgb_mix(k_violet, k_teal, (int)(v * 512.0f));
            paint_put(s, x, y, rgb, clampi(level * 255 / 4, 0, 255));
        }
    }
    SDL_Texture *texture = paint_texture(renderer, s);
    if (texture != NULL) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_ADD);
    }
    return texture;
}

/* The aurora is drawn in narrow slices, each rippled and pulsed on its own. */
void backdrop_aurora_draw(SDL_Renderer *renderer, SDL_Texture *aurora, int view_w, int base_y, int alpha_min, int alpha_span, float time)
{
    for (int x = 0; x < view_w; x += AURORA_SLICE) {
        const float fx = (float)x;
        const float sway = 3.0f * sinf(time * 0.45f + fx * 0.025f) +
                           4.0f * sinf(time * 0.21f + fx * 0.011f + 1.0f);
        const float pulse = 0.5f + 0.5f * sinf(time * 0.33f + fx * 0.016f);
        const SDL_Rect src = { x, 0, AURORA_SLICE, AURORA_H };
        const SDL_Rect dst = { x, base_y + (int)floorf(sway + 0.5f),
                               AURORA_SLICE, AURORA_H };
        SDL_SetTextureAlphaMod(aurora, (Uint8)((float)alpha_min + (float)alpha_span * pulse));
        SDL_RenderCopy(renderer, aurora, &src, &dst);
    }
}
