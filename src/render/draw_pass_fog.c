/*
 * draw_pass_fog.[ch] - The fog of Blizzard Pass (see draw_pass_fog.h).
 */
#include "render/draw_pass_fog.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/paint.h"
#include "world/level_builder.h"
#include "world/wind.h"

typedef struct FogBank {
    float top;          /* the bank's top edge, in px from the screen's top (the near ones are lowest) */
    float depth;        /* how far down it reaches from the top, px */
    float parallax;     /* how much of the camera's movement it follows (the far one least) */
    float drift;        /* px/s it rolls to the left */
    float strength;     /* its brightest level (of the dither's 0..3) */
    uint32_t rgb;       /* its colour at full level, added over the scene (a cold grey-blue) */
} FogBank;

static const FogBank k_banks[PASS_FOG_BANKS] = {
    { 96.0f, 70.0f, 0.30f, 7.0f, 2.1f, 0x2a3c66 },      /* far: among the mountains' feet */
    { 128.0f, 64.0f, 0.62f, 13.0f, 2.5f, 0x354a78 },    /* middle: over the slopes behind the terrain */
    { 168.0f, 56.0f, 1.00f, 22.0f, 3.0f, 0x44608f },    /* low: along the ground, the thickest */
};

float pass_fog_density(int bank, float world_x, float time)
{
    const float x = world_x;
    const float b = (float)bank;
    const float lumps = 0.5f + 0.5f * sinf(x * 0.021f + b * 1.7f) * sinf(x * 0.0073f + b * 0.9f + time * 0.11f);
    const float fine = 0.5f + 0.5f * sinf(x * 0.063f + b * 2.9f + time * 0.37f);
    return clampf(0.25f + 0.85f * lumps * (0.65f + 0.35f * fine), 0.0f, 1.0f);
}

/* The points of one bank at each of its three levels, gathered so each level is one draw call (not tens of thousands). */
#define FOG_LEVELS 3
#define FOG_MAX_POINTS (MAX_SCREEN_W * 96)

void draw_pass_fog(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    static SDL_Point points[FOG_LEVELS][FOG_MAX_POINTS];
    int count[FOG_LEVELS];
    const float gust = 1.0f + 0.5f * wind_warning(&game->pass.wind);                         /* it thickens as a gust comes */
    const int width = view_w < MAX_SCREEN_W ? view_w : MAX_SCREEN_W;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int bank = 0; bank < PASS_FOG_BANKS; bank++) {
        const FogBank *fb = &k_banks[bank];
        const int top = (int)fb->top;
        const int bottom = top + (int)fb->depth;
        for (int l = 0; l < FOG_LEVELS; l++) {
            count[l] = 0;
        }
        for (int x = 0; x < width; x++) {
            const float wx = (float)x + (float)camera_px * fb->parallax - time * fb->drift;     /* the bank rolls to the left: the world slides right past it */
            const float density = pass_fog_density(bank, wx, time) * gust;
            for (int y = top; y < bottom; y++) {
                const float u = (float)(y - top) / fb->depth;
                const float profile = u < 0.35f ? u / 0.35f : 1.0f - (u - 0.35f) / 0.65f * 0.4f;  /* soft at the top, thickest low down */
                const int level = dither_level(density * profile * fb->strength * 0.95f, x, y);
                if (level > 0) {
                    const int l = (level > FOG_LEVELS ? FOG_LEVELS : level) - 1;
                    points[l][count[l]++] = (SDL_Point){ x, y };
                }
            }
        }
        for (int l = 0; l < FOG_LEVELS; l++) {
            if (count[l] > 0) {
                const int k = l + 1;
                SDL_SetRenderDrawColor(renderer, (Uint8)(rgb_r(fb->rgb) * k / FOG_LEVELS), (Uint8)(rgb_g(fb->rgb) * k / FOG_LEVELS), (Uint8)(rgb_b(fb->rgb) * k / FOG_LEVELS), 255);
                SDL_RenderDrawPoints(renderer, points[l], count[l]);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
