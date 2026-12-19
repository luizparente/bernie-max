#include "render/lighting.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/paint.h"
#include "presentation/tilestyle.h"

typedef struct GlowSpec {
    int radius;
    int bands;          /* brightness steps from edge to centre */
    uint32_t rgb;
    float falloff;      /* >1 pulls the light in toward the centre */
} GlowSpec;

static const GlowSpec k_glows[GLOW_COUNT] = {
    [GLOW_MOON] = { 60, 6, 0x6a8fd8, 2.0f },
    [GLOW_WARM] = { 15, 4, 0xff9a40, 1.6f },
    [GLOW_GOLD] = { 14, 4, 0xffd55a, 1.6f },
    [GLOW_ICE]  = { 11, 3, 0xa6ccff, 1.8f },
    /* A floating present's glow is the colour of its box. */
    [GLOW_PRESENT_0] = { 18, 3, 0xe0352b, 1.3f },
    [GLOW_PRESENT_1] = { 18, 3, 0x2f9a4a, 1.3f },
    [GLOW_PRESENT_2] = { 18, 3, 0x4a7de0, 1.3f },
    [GLOW_EVIL_EYE]  = { 7, 4, 0xff2a1a, 1.5f },
    [GLOW_EVIL_AURA] = { 20, 4, 0xc01820, 2.2f },
    [GLOW_EMBER] = { 9, 4, 0xff6a1e, 1.7f },
    [GLOW_FIRE]  = { 24, 5, 0xff8a1e, 1.6f },
    [GLOW_LAVA]  = { 36, 5, 0xff4a10, 2.1f },
    [GLOW_SPIRIT] = { 30, 5, 0x3ae6f2, 1.8f },
    [GLOW_GHOST] = { 18, 3, 0x6dffa0, 1.3f },       /* a present's own numbers (radius, bands, falloff), green: the user asked for it "exactly like the presents" */
    [GLOW_LAMP_OUTER]  = { 15, 8, 0xd8501a, 1.9f },
    [GLOW_LAMP_MID]    = { 10, 8, 0xff9a30, 1.6f },
    [GLOW_LAMP_CORE]   = {  5, 8, 0xffe8b0, 1.3f },
    [GLOW_TORCH_OUTER] = { 24, 8, 0xd8501a, 1.9f },
    [GLOW_TORCH_MID]   = { 15, 8, 0xff9a30, 1.6f },
    [GLOW_TORCH_CORE]  = {  8, 8, 0xffe8b0, 1.3f },
};

static SDL_Texture *make_glow(SDL_Renderer *renderer, const GlowSpec *spec)
{
    const int size = spec->radius * 2 + 1;
    SDL_Surface *s = paint_surface(size, size);
    if (s == NULL) {
        return NULL;
    }
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const float dx = (float)(x - spec->radius);
            const float dy = (float)(y - spec->radius);
            const float d = sqrtf(dx * dx + dy * dy) / (float)spec->radius;
            if (d >= 1.0f) {
                continue;
            }
            const float strength = powf(1.0f - d, spec->falloff);
            const int level = dither_level(strength * (float)spec->bands, x, y);
            if (level > 0) {
                const int alpha = level * 255 / spec->bands;      /* level <= bands: strength <= 1 */
                paint_put(s, x, y, spec->rgb, alpha);
            }
        }
    }
    SDL_Texture *texture = paint_texture(renderer, s);
    if (texture != NULL) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_ADD);
    }
    return texture;
}

#define VIGNETTE_LEVELS 3
#define VIGNETTE_STEP_ALPHA 30
#define VIGNETTE_RGB 0x03051a

static SDL_Texture *make_vignette(SDL_Renderer *renderer, int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    const float half_w = (float)view_w / 2.0f;
    const float half_h = (float)SCREEN_H / 2.0f;
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < view_w; x++) {
            const float nx = ((float)x + 0.5f - half_w) / half_w;
            const float ny = ((float)y + 0.5f - half_h) / half_h;
            /* Horizontally gentle: a wide screen must not look tunnelled. */
            const float d = sqrtf(nx * nx * 0.45f + ny * ny * 0.85f);
            float v = (d - 0.55f) / 0.6f;
            v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
            const int level = dither_level(v * v * (float)VIGNETTE_LEVELS, x, y);
            if (level > 0) {
                paint_put(s, x, y, VIGNETTE_RGB, level * VIGNETTE_STEP_ALPHA);
            }
        }
    }
    SDL_Texture *texture = paint_texture(renderer, s);
    if (texture != NULL) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    }
    return texture;
}

bool lighting_create(Lighting *lighting, SDL_Renderer *renderer, int view_w)
{
    memset(lighting, 0, sizeof *lighting);
    for (int i = 0; i < GLOW_COUNT; i++) {
        lighting->glow_radius[i] = k_glows[i].radius;
        lighting->glow[i] = make_glow(renderer, &k_glows[i]);
        if (lighting->glow[i] == NULL) {
            lighting_destroy(lighting);
            return false;
        }
    }
    lighting->vignette = make_vignette(renderer, view_w);
    if (lighting->vignette == NULL) {
        lighting_destroy(lighting);
        return false;
    }
    return true;
}

void lighting_destroy(Lighting *lighting)
{
    for (int i = 0; i < GLOW_COUNT; i++) {
        if (lighting->glow[i] != NULL) {
            SDL_DestroyTexture(lighting->glow[i]);
        }
    }
    if (lighting->vignette != NULL) {
        SDL_DestroyTexture(lighting->vignette);
    }
    memset(lighting, 0, sizeof *lighting);
}

void lighting_glow(SDL_Renderer *renderer, const Lighting *lighting,
                   GlowKind kind, int x, int y, int strength)
{
    if (strength <= 0) {
        return;
    }
    const int r = lighting->glow_radius[kind];
    const SDL_Rect dst = { x - r, y - r, r * 2 + 1, r * 2 + 1 };
    SDL_SetTextureAlphaMod(lighting->glow[kind],
                           (Uint8)(strength > 255 ? 255 : strength));
    SDL_RenderCopy(renderer, lighting->glow[kind], NULL, &dst);
}

void lighting_vignette(SDL_Renderer *renderer, const Lighting *lighting)
{
    SDL_RenderCopy(renderer, lighting->vignette, NULL, NULL);
}
