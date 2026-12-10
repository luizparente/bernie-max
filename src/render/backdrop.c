#include "render/backdrop.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_parts.h"
#include "render/paint.h"
#include "core/rng.h"

#define HORIZON_Y BACKDROP_HORIZON_Y
#define STRIP_W BACKDROP_STRIP_W
#define FAR_STRIP_WIDTH BACKDROP_FAR_STRIP_W
#define NEAR_STRIP_WIDTH BACKDROP_NEAR_STRIP_W

/* The night's palette (the day's, Glimmer Lake's, is in backdrop_lake.c: the same painters in backdrop_parts.c, other colours). */
static const uint32_t k_sky[] = {
    0x050920, 0x0a1137, 0x101a52, 0x182a6c, 0x233f88, 0x3157a4, 0x4875ba,
    0x6a94c9, 0x93b5d8,
};
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))

static const uint32_t k_abyss[4] = { 0x03050f, 0x060a1c, 0x0a1230, 0x101a44 };

static const uint32_t k_moon[4] = { 0xb9b490, 0xd9d4ae, 0xf1ecc8, 0xfffbe2 };

static const BackdropClouds k_clouds = { 0x86a6dc, 0x506fb0, 0x2b3f7c, 150, 90, 7, 44, 62 };

static const BackdropPine k_far_pines = { 0x241824, 0x14224e, 0x213b74, 0x7c98d0 };

static const BackdropPine k_near_pines = { 0x241824, 0x0b1636, 0x16285c, 0x8aa4d6 };

/* ------------------------------------------------------------------------
 * Stars
 * ---------------------------------------------------------------------- */

static void make_stars(Backdrop *bd)
{
    uint32_t seed = 0x2545f491u;    /* fixed seed: the sky never changes */
    const int wanted = 78 * bd->view_w / MIN_SCREEN_W;
    int count = 0;

    for (int i = 0; i < wanted * 3 && count < BACKDROP_MAX_STARS &&
                    count < wanted; i++) {
        seed = rng_hash(seed + 0x9e3779b9u);
        const int x = (int)(seed % (uint32_t)bd->view_w);
        seed = rng_hash(seed);
        /* More stars high up, thinning toward the horizon. */
        const float t = (float)(seed % 1000u) / 1000.0f;
        const int y = (int)(t * t * 124.0f);
        const int dx = x - bd->moon_x;
        const int dy = y - bd->moon_y;
        if (dx * dx + dy * dy < 24 * 24) {
            continue;               /* the moon outshines them */
        }
        seed = rng_hash(seed);
        const uint32_t pick = seed % 10u;
        Star *star = &bd->stars[count++];
        star->x = x;
        star->y = y;
        star->phase = (float)(seed % 628u) / 100.0f;
        star->rate = 0.8f + (float)((seed >> 8) % 300u) / 100.0f;
        star->rgb = pick < 6 ? 0xdce8ff : (pick < 8 ? 0xfff2b0 : 0xb9d2ff);
        star->bright = pick == 9 || (seed >> 20) % 9u == 0;
    }
    bd->star_count = count;
}

/* ------------------------------------------------------------------------
 * Aurora: shimmering curtains of light, painted once, rippled when drawn
 * ---------------------------------------------------------------------- */

#define AURORA_H 84
#define AURORA_SLICE 4

static SDL_Texture *make_aurora(SDL_Renderer *renderer, int width)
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

/* ------------------------------------------------------------------------
 * The forest's two mountain ranges (the shapes and painter are backdrop_parts.c's)
 * ---------------------------------------------------------------------- */

static SDL_Surface *build_far_mountains(void)
{
    static const BackdropRange far_range = { 30, 96, 40, 14, 28, 50,
                                             0x3b5c9c, 0x2a4580, 0x6f93c6,
                                             0xe6f1ff, 0xa5bde3, 0xfa11u, 40 };
    return backdrop_build_mountains(&far_range, FAR_STRIP_WIDTH);
}

static SDL_Surface *build_near_mountains(void)
{
    static const BackdropRange near_range = { 0, 64, 22, 8, 14, 40,
                                              0x273f78, 0x1a2c5c, 0x3e5c98,
                                              0xc4d6f2, 0x8ea6d4, 0x4ea2u, 170 };
    return backdrop_build_mountains(&near_range, NEAR_STRIP_WIDTH);
}

/* ------------------------------------------------------------------------
 * A cabin with a lit window
 * ---------------------------------------------------------------------- */

#define CABIN_X 520

/* A little cabin in the distance; returns its window's position. */
static void paint_cabin(SDL_Surface *s, BackdropLight *window)
{
    const int cx = CABIN_X;
    const int base = HORIZON_Y;

    paint_rect(s, cx - 13, base - 14, 26, 14, 0x2a2142, 255);   /* walls */
    paint_rect(s, cx + 6, base - 14, 7, 14, 0x211a37, 255);     /* shaded end */
    paint_rect(s, cx + 7, base - 24, 4, 8, 0x241c38, 255);      /* chimney */
    paint_rect(s, cx + 6, base - 25, 6, 2, 0xcfdcf3, 255);
    for (int row = 0; row < 11; row++) {                        /* roof */
        const int half = 17 - row * 17 / 11;
        for (int dx = -half; dx <= half; dx++) {
            uint32_t rgb = row < 3 ? (dx > 0 ? 0xe8f2ff : 0xb4c8ea)
                                   : (dx > 0 ? 0x6e7fb8 : 0x4a5a94);
            paint_put(s, cx + dx, base - 14 - row, rgb, 255);
        }
    }
    paint_rect(s, cx - 8, base - 10, 5, 4, 0x4a3550, 255);      /* window */
    paint_rect(s, cx - 7, base - 9, 3, 2, 0xffd26e, 255);
    paint_put(s, cx - 7, base - 9, 0xfff3c0, 255);
    paint_rect(s, cx + 1, base - 8, 4, 8, 0x150f26, 255);       /* door */
    for (int i = 0; i < 4; i++) {                               /* smoke */
        paint_put(s, cx + 9 + (i % 2), base - 28 - i * 3, 0xa8b8dc, 110 - i * 22);
    }
    window->x = cx - 5;
    window->y = base - 8;
}

static SDL_Surface *build_far_forest(BackdropLight *window)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s != NULL) {
        backdrop_paint_pines(s, 0x7f0e5a11u, 8, 9, 2, 8, 6, &k_far_pines, CABIN_X - 22, CABIN_X + 22);
        paint_cabin(s, window);
    }
    return s;
}

static SDL_Surface *build_near_pines(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s != NULL) {
        backdrop_paint_pines(s, 0x9e3779b9u, 22, 20, 2, 7, 8, &k_near_pines, 0, 0);
    }
    return s;
}

/* ------------------------------------------------------------------------
 * Creation
 * ---------------------------------------------------------------------- */

bool backdrop_layer_make(ParallaxLayer *layer, SDL_Renderer *renderer,
                       SDL_Surface *surface, int speed_percent, float drift)
{
    if (surface == NULL) {
        return false;
    }
    layer->width = surface->w;
    layer->speed_percent = speed_percent;
    layer->drift = drift;
    layer->texture = paint_texture(renderer, surface);
    if (layer->texture != NULL) {
        SDL_SetTextureBlendMode(layer->texture, SDL_BLENDMODE_BLEND);
    }
    return layer->texture != NULL;
}

enum {
    LAYER_CLOUDS,
    LAYER_FAR_MOUNTAINS,
    LAYER_FAR_MIST,
    LAYER_NEAR_MOUNTAINS,
    LAYER_FAR_FOREST,
    LAYER_LOW_MIST,
    LAYER_NEAR_PINES
};

_Static_assert(LAYER_NEAR_PINES + 1 == BACKDROP_LAYERS, "layer list mismatch");

static bool build_layers(Backdrop *bd, SDL_Renderer *renderer)
{
    BackdropLight window = { LAYER_FAR_FOREST, 0, 0 };

    /* Each surface is made as its layer is reached: a layer that fails leaves no later picture unclaimed. */
    const bool ok =
        backdrop_layer_make(&bd->layers[LAYER_CLOUDS], renderer, backdrop_build_clouds(&k_clouds, 0xc10dU), 4,
                   2.2f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MOUNTAINS], renderer,
                   build_far_mountains(), 9, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MIST], renderer,
                   backdrop_build_mist(HORIZON_Y - 18, 22, 0x9ab6e2, 150, 0.4f), 14,
                   3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_MOUNTAINS], renderer,
                   build_near_mountains(), 20, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_FOREST], renderer,
                   build_far_forest(&window), 34, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_LOW_MIST], renderer,
                   backdrop_build_mist(HORIZON_Y - 6, 13, 0xb4c8ee, 130, 2.0f), 44,
                   -2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_PINES], renderer, build_near_pines(),
                   58, 0.0f);
    if (ok) {
        bd->lights[bd->light_count++] = window;
    }
    return ok;
}

bool backdrop_create(Backdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->moon_x = view_w * 206 / MIN_SCREEN_W;   /* upper right, at any width */
    bd->moon_y = 38;
    bd->aurora_h = AURORA_H;

    SDL_Surface *sky = paint_surface(view_w, SCREEN_H);
    if (sky != NULL) {
        backdrop_paint_sky(sky, k_sky, SKY_COUNT);
        backdrop_paint_depths(sky, k_abyss);
        backdrop_paint_orb(sky, bd->moon_x, bd->moon_y, k_moon, true);
    }
    bd->sky = paint_texture(renderer, sky);
    bd->aurora = make_aurora(renderer, view_w);
    make_stars(bd);

    if (bd->sky == NULL || bd->aurora == NULL || !build_layers(bd, renderer)) {
        backdrop_destroy(bd);
        return false;
    }
    return true;
}

void backdrop_destroy(Backdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->aurora != NULL) {
        SDL_DestroyTexture(bd->aurora);
    }
    for (int i = 0; i < BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

/* ------------------------------------------------------------------------
 * Drawing
 * ---------------------------------------------------------------------- */

static void draw_stars(SDL_Renderer *renderer, const Backdrop *bd, float time)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < bd->star_count; i++) {
        const Star *star = &bd->stars[i];
        /* Mostly steady with a brighter beat now and then: a sharper curve
         * reads as twinkling, not as a slow fade. */
        const float wave = sinf(time * star->rate + star->phase);
        const float b = clampf(0.62f + 0.5f * wave, 0.25f, 1.0f);
        const int alpha = (int)(b * 255.0f);
        const SDL_Rect dot = { star->x, star->y, 1, 1 };
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(star->rgb),
                               (Uint8)rgb_g(star->rgb),
                               (Uint8)rgb_b(star->rgb), (Uint8)alpha);
        SDL_RenderFillRect(renderer, &dot);
        if (star->bright && b > 0.85f) {
            const SDL_Rect arms[4] = { { star->x - 1, star->y, 1, 1 },
                                       { star->x + 1, star->y, 1, 1 },
                                       { star->x, star->y - 1, 1, 1 },
                                       { star->x, star->y + 1, 1, 1 } };
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(star->rgb),
                                   (Uint8)rgb_g(star->rgb),
                                   (Uint8)rgb_b(star->rgb), 120);
            SDL_RenderFillRects(renderer, arms, 4);
        }
    }
}

/* The aurora is drawn in narrow slices, each rippled and pulsed on its own. */
static void draw_aurora(SDL_Renderer *renderer, const Backdrop *bd, float time)
{
    const int base_y = 20;

    for (int x = 0; x < bd->view_w; x += AURORA_SLICE) {
        const float fx = (float)x;
        const float sway = 3.0f * sinf(time * 0.45f + fx * 0.025f) +
                           4.0f * sinf(time * 0.21f + fx * 0.011f + 1.0f);
        const float pulse = 0.5f + 0.5f * sinf(time * 0.33f + fx * 0.016f);
        const SDL_Rect src = { x, 0, AURORA_SLICE, bd->aurora_h };
        const SDL_Rect dst = { x, base_y + (int)floorf(sway + 0.5f),
                               AURORA_SLICE, bd->aurora_h };
        SDL_SetTextureAlphaMod(bd->aurora, (Uint8)(20.0f + 58.0f * pulse));
        SDL_RenderCopy(renderer, bd->aurora, &src, &dst);
    }
}

static int layer_shift(const ParallaxLayer *layer, int camera_px, float time)
{
    const int scrolled = camera_px * layer->speed_percent / 100 +
                         (int)floorf(time * layer->drift);
    return ((scrolled % layer->width) + layer->width) % layer->width;
}

static void draw_layer(SDL_Renderer *renderer, const ParallaxLayer *layer,
                       int shift, int view_w)
{
    for (int x = -shift; x < view_w; x += layer->width) {
        const SDL_Rect dst = { x, 0, layer->width, SCREEN_H };
        SDL_RenderCopy(renderer, layer->texture, NULL, &dst);
    }
}

void backdrop_layer_draw(SDL_Renderer *renderer, const ParallaxLayer *layer,
                         int camera_px, float time, int view_w)
{
    draw_layer(renderer, layer, layer_shift(layer, camera_px, time), view_w);
}

/* Lit windows flicker like a fire behind the glass. */
static void draw_lights(SDL_Renderer *renderer, const Backdrop *bd,
                        const Lighting *lighting, int layer_index, int shift,
                        float time)
{
    for (int i = 0; i < bd->light_count; i++) {
        const BackdropLight *light = &bd->lights[i];
        if (light->layer != layer_index) {
            continue;
        }
        const ParallaxLayer *layer = &bd->layers[layer_index];
        const float flicker = 0.78f + 0.12f * sinf(time * 9.0f + (float)light->x) +
                              0.10f * sinf(time * 23.7f);
        for (int x = light->x - shift; x < bd->view_w + 16; x += layer->width) {
            lighting_glow(renderer, lighting, GLOW_WARM, x, light->y,
                          (int)(flicker * 190.0f));
        }
    }
}

void backdrop_draw(SDL_Renderer *renderer, const Backdrop *bd,
                   const Lighting *lighting, int camera_px, float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };

    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    draw_stars(renderer, bd, time);
    draw_aurora(renderer, bd, time);
    lighting_glow(renderer, lighting, GLOW_MOON, bd->moon_x, bd->moon_y,
                  (int)(120.0f + 14.0f * sinf(time * 0.6f)));

    for (int i = 0; i < BACKDROP_LAYERS; i++) {
        const int shift = layer_shift(&bd->layers[i], camera_px, time);
        draw_layer(renderer, &bd->layers[i], shift, bd->view_w);
        draw_lights(renderer, bd, lighting, i, shift, time);
    }
}
