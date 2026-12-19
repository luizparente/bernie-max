/*
 * draw_flame_light.c - The light of a flame (see draw_flame_light.h).
 */
#include "render/draw_flame_light.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/paint.h"

#define OUTER_STRENGTH  125         /* the rim: about what the old glow gave, but in eight steps and ember-red at its edge */
#define MID_STRENGTH    170
#define CORE_STRENGTH   190
#define POOL_ROWS       3
#define POOL_STEP_ALPHA 34

#define LIGHT_WHITE     0xfff6d0
#define LIGHT_GOLD      0xffd060
#define LIGHT_AMBER     0xff9024
#define LIGHT_POOL      0xff9a3c
#define EMBER_HOT       0xffe08a
#define EMBER_COOL      0xff7a22

static const GlowKind k_outer[FLAME_SIZES] = { GLOW_LAMP_OUTER, GLOW_TORCH_OUTER };
static const GlowKind k_mid[FLAME_SIZES]   = { GLOW_LAMP_MID,   GLOW_TORCH_MID };
static const GlowKind k_core[FLAME_SIZES]  = { GLOW_LAMP_CORE,  GLOW_TORCH_CORE };
static const int k_reach[FLAME_SIZES]      = { 15, 24 };

int flame_light_reach(FlameSize size)
{
    return k_reach[size];
}

float flame_flicker(float time, float seed)
{
    return 1.0f + 0.07f * sinf(time * 11.0f + seed * 1.7f) + 0.05f * sinf(time * 27.0f + seed * 3.1f);
}

/* One additive pixel of `rgb` at brightness `alpha`. */
static void light_pixel(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int alpha)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, (Uint8)clampi(alpha, 0, 255));
    SDL_RenderDrawPoint(renderer, x, y);
}

/* The warm pool the flame throws on the ground under it: a flat ellipse of dithered light, brightest right under the flame, no wider than the reach. */
static void pool(SDL_Renderer *renderer, const FlameLight *flame, float flick)
{
    const int half = k_reach[flame->size] * 4 / 5;
    for (int row = 0; row < POOL_ROWS; row++) {
        const float across = 1.0f - (float)row / (float)POOL_ROWS;
        for (int dx = -half; dx <= half; dx++) {
            const float u = 1.0f - (float)abs(dx) / (float)(half + 1);
            const float value = u * u * across * 4.0f * flick * clampf(flame->power, 0.0f, 1.2f);
            const int level = dither_level(value, flame->x + dx, flame->floor_y + row);
            light_pixel(renderer, flame->x + dx, flame->floor_y + row, LIGHT_POOL, clampi(level, 0, 4) * POOL_STEP_ALPHA);
        }
    }
}

void flame_light_under(SDL_Renderer *renderer, const Lighting *lighting, const FlameLight *flame)
{
    if (flame->power <= 0.0f) {
        return;
    }
    const float flick = flame_flicker(flame->time, flame->seed);
    const float power = clampf(flame->power, 0.0f, 1.5f) * flick;
    lighting_glow(renderer, lighting, k_outer[flame->size], flame->x, flame->y, (int)((float)OUTER_STRENGTH * power));
    lighting_glow(renderer, lighting, k_mid[flame->size], flame->x, flame->y, (int)((float)MID_STRENGTH * power));
    if (flame->floor_y >= 0 && flame->floor_y - flame->y < k_reach[flame->size]) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        pool(renderer, flame, flick);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
}

/* A spike of light from the flame along (dx, dy): white at the root, gold, then amber, thinning to every other pixel at its tip. */
static void spike(SDL_Renderer *renderer, const FlameLight *flame, int dx, int dy, int length, int alpha)
{
    for (int d = 2; d <= length; d++) {
        const float u = (float)d / (float)length;
        if (u > 0.7f && d % 2 == 1) {
            continue;                                                  /* the tip is dotted, so it dies away rather than stops */
        }
        light_pixel(renderer, flame->x + dx * d, flame->y + dy * d, u < 0.3f ? LIGHT_WHITE : (u < 0.62f ? LIGHT_GOLD : LIGHT_AMBER), alpha - (int)((float)alpha * u * 0.7f));
    }
}

/* The twinkle: four short diagonal glints that come and go on a long beat, so the flame seems to catch the eye now and then. */
static void twinkle(SDL_Renderer *renderer, const FlameLight *flame)
{
    const float beat = fmodf(flame->time * 0.8f + flame->seed * 0.37f, 1.0f);
    if (beat > 0.22f) {
        return;
    }
    const float swell = sinf(beat / 0.22f * 3.14159f);
    const int reach = 2 + (int)((float)(k_reach[flame->size] / 8) * swell);
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sy = -1; sy <= 1; sy += 2) {
            for (int d = 2; d <= reach; d++) {
                light_pixel(renderer, flame->x + sx * d, flame->y + sy * d, d == 2 ? LIGHT_WHITE : LIGHT_GOLD, (int)(200.0f * swell));
            }
        }
    }
}

/* The embers: sparks that lift off the flame, sway as they climb and go out before they pass the reach, each on its own beat. */
static void embers(SDL_Renderer *renderer, const FlameLight *flame)
{
    const int rise = k_reach[flame->size] - 5;
    const float scale = (float)k_reach[flame->size] / 24.0f;
    for (int i = 0; i < flame->embers && i < MAX_FLAME_EMBERS; i++) {
        const float life = fmodf(flame->time * (0.55f + 0.07f * (float)(i % 3)) + (float)i * 0.173f + flame->seed * 0.29f, 1.0f);
        if (life > 0.88f) {
            continue;
        }
        const float sway = sinf(flame->time * 2.3f + (float)i * 1.9f + flame->seed) * (0.5f + 2.5f * life) * scale;
        const int x = flame->x + (int)floorf(sway + (float)((i % 3) - 1) * 1.5f * scale + 0.5f);
        const int y = flame->y - 3 - (int)(life * (float)(rise - 3));
        if (life > 0.6f && ((int)(flame->time * 30.0f) + i) % 2 == 0) {
            continue;                                                  /* it gutters before it goes out */
        }
        light_pixel(renderer, x, y, life < 0.45f ? EMBER_HOT : EMBER_COOL, (int)(255.0f * (1.0f - life * 0.8f)));
    }
}

void flame_light_over(SDL_Renderer *renderer, const Lighting *lighting, const FlameLight *flame)
{
    if (flame->power <= 0.0f) {
        return;
    }
    const float flick = flame_flicker(flame->time, flame->seed);
    const float power = clampf(flame->power, 0.0f, 1.5f) * flick;
    lighting_glow(renderer, lighting, k_core[flame->size], flame->x, flame->y, (int)((float)CORE_STRENGTH * power * clampf(flame->bloom, 0.0f, 1.0f)));
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    const int arm = (int)((float)k_reach[flame->size] * 0.5f * clampf(power, 0.6f, 1.2f));      /* the arms end inside the reach */
    spike(renderer, flame, 1, 0, arm, 170);
    spike(renderer, flame, -1, 0, arm, 170);
    spike(renderer, flame, 0, -1, arm * 4 / 3, 190);
    spike(renderer, flame, 0, 1, arm * 2 / 3, 120);
    twinkle(renderer, flame);
    embers(renderer, flame);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
