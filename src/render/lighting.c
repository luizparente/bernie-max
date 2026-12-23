#include "render/lighting.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/paint.h"
#include "render/soft_glow.h"
#include "presentation/tilestyle.h"

/* Every glow is the one glow of the game (soft_glow.h): full at its middle and fading along the same curve to nothing at `radius`. */
typedef struct GlowSpec {
    int radius;
    uint32_t rgb;
} GlowSpec;

static const GlowSpec k_glows[GLOW_COUNT] = {
    [GLOW_MOON] = { 76, 0x6a8fd8 },
    [GLOW_WARM] = { 20, 0xff9a40 },
    [GLOW_GOLD] = { 18, 0xffd55a },
    [GLOW_ICE]  = { 14, 0xa6ccff },
    /* A floating present's glow is the colour of its box. */
    [GLOW_PRESENT_0] = { 23, 0xe0352b },
    [GLOW_PRESENT_1] = { 23, 0x2f9a4a },
    [GLOW_PRESENT_2] = { 23, 0x4a7de0 },
    [GLOW_EVIL_EYE]  = { 9, 0xff2a1a },
    [GLOW_EVIL_AURA] = { 24, 0xc01820 },
    [GLOW_EMBER] = { 12, 0xff6a1e },
    [GLOW_FIRE]  = { 30, 0xff8a1e },
    [GLOW_LAVA]  = { 46, 0xff4a10 },
    [GLOW_SPIRIT] = { 38, 0x3ae6f2 },
    [GLOW_GHOST] = { 23, 0x6dffa0 },       /* a present's own size, green: the user asked for it "exactly like the presents" */
    /* A flame's three layers keep their radii (the user, 2026-12-18: "I didn't mean increase its radius"). */
    [GLOW_LAMP_OUTER]  = { 15, 0xd8501a },
    [GLOW_LAMP_MID]    = { 10, 0xff9a30 },
    [GLOW_LAMP_CORE]   = {  5, 0xffe8b0 },
    [GLOW_TORCH_OUTER] = { 24, 0xd8501a },
    [GLOW_TORCH_MID]   = { 15, 0xff9a30 },
    [GLOW_TORCH_CORE]  = {  8, 0xffe8b0 },
    [GLOW_BULB] = {  8, 0xffffff },
    [GLOW_STAR] = { 24, 0xffffff },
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
            const int alpha = soft_glow_alpha(1.0f - sqrtf(dx * dx + dy * dy) / (float)spec->radius, 255.0f, x, y);
            if (alpha > 0) {
                paint_put(s, x, y, spec->rgb, alpha > 255 ? 255 : alpha);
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

void lighting_glow_tinted(SDL_Renderer *renderer, const Lighting *lighting, GlowKind kind, int x, int y, uint32_t rgb, int strength)
{
    SDL_SetTextureColorMod(lighting->glow[kind], (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb);
    lighting_glow(renderer, lighting, kind, x, y, strength);
    SDL_SetTextureColorMod(lighting->glow[kind], 255, 255, 255);
}

void lighting_vignette(SDL_Renderer *renderer, const Lighting *lighting)
{
    SDL_RenderCopy(renderer, lighting->vignette, NULL, NULL);
}
