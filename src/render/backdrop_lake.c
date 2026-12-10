/*
 * backdrop_lake.[ch] - The scenery behind Glimmer Lake (see backdrop_lake.h).
 */
#include "render/backdrop_lake.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/sprite_tree.h"
#include "world/tree.h"

#define STRIP_W BACKDROP_STRIP_W

/* The day's palette. The forest's night, repainted in daylight: the same painters (backdrop_parts.c), the same layers in the same
 * order, the same shapes of cloud, mountain and pine; only the colours are the sun's. */
static const uint32_t k_sky[] = { 0x2a62c0, 0x3774d0, 0x4688dd, 0x5c9ce8, 0x76b2f0, 0x92c5f4, 0xb0d8f8, 0xcde8fb, 0xe2f3fe };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))

static const uint32_t k_depths[4] = { 0x08284d, 0x0c3763, 0x14497d, 0x1e5f9b };

static const uint32_t k_sun[4] = { 0xf6b93c, 0xffd25c, 0xffe88a, 0xfffbd8 };

static const BackdropClouds k_clouds = { 0xffffff, 0xdbe8f8, 0xa3bde2, 235, 140, 5, 40, 58 };

static const BackdropRange k_far_range = { 52, 96, 44, 16, 30, 50, 0x7ea6e0, 0x5a82c4, 0xb4d0f0, 0xffffff, 0xc4d9f4, 0xfa11u, 40 };

static const BackdropRange k_near_range = { 21, 64, 24, 8, 14, 40, 0x5f89c8, 0x44699f, 0x86aada, 0xf0f7ff, 0xb0c8ec, 0x4ea2u, 170 };

#define FAR_HAZE_RGB 0xb4d0f0
#define FAR_HAZE_PERCENT 150            /* of 256: the far pines are well into the haze... */
#define NEAR_HAZE_PERCENT 34            /* ...the near ones barely */

/* ---- The sky and the sun ----------------------------------------------------------------------------- */

#define SUN_HALO_RADIUS 46

/* The sun: the moon's sphere in warm tones with a halo that fades into the sky in dithered steps (the forest's moon has its glow too). */
static SDL_Surface *paint_sky(int view_w, int *sun_x, int *sun_y)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    *sun_x = view_w * 206 / MIN_SCREEN_W;           /* where the forest's moon is: upper right, at any width */
    *sun_y = 38;
    for (int y = *sun_y - SUN_HALO_RADIUS; y <= *sun_y + SUN_HALO_RADIUS; y++) {
        for (int x = *sun_x - SUN_HALO_RADIUS; x <= *sun_x + SUN_HALO_RADIUS; x++) {
            const float d = sqrtf((float)((x - *sun_x) * (x - *sun_x) + (y - *sun_y) * (y - *sun_y)));
            uint32_t rgb;
            int alpha;
            if (d > (float)SUN_HALO_RADIUS || !paint_get(s, x, y, &rgb, &alpha)) {
                continue;
            }
            const float fall = 1.0f - d / (float)SUN_HALO_RADIUS;
            const int level = dither_level(fall * fall * 3.0f, x, y);
            if (level > 0) {
                paint_put(s, x, y, rgb_mix(rgb, 0xfff6d0, level * 52), 255);
            }
        }
    }
    backdrop_paint_orb(s, *sun_x, *sun_y, k_sun, false);
    return s;
}

/* ---- Pines: the forest's own trees ------------------------------------------------------------------- */

/* Blends every painted pixel of `s` toward `haze` by `percent`/256: distance. */
static void haze_strip(SDL_Surface *s, uint32_t haze, int percent)
{
    for (int y = 0; y < s->h; y++) {
        for (int x = 0; x < s->w; x++) {
            uint32_t rgb;
            int alpha;
            if (paint_get(s, x, y, &rgb, &alpha) && alpha > 0) {
                paint_put(s, x, y, rgb_mix(rgb, haze, percent), alpha);
            }
        }
    }
}

/*
 * A row of the forest's pines (the very sprites the forest is planted with: sprite_tree.c) along a strip: sizes `min_size`..`max_size`,
 * spaced `gap`..`gap + jitter` apart, never closer to the strip's ends than their width (so it repeats), their snow lines on the
 * horizon.
 */
static SDL_Surface *paint_tree_row(uint32_t seed, int min_size, int max_size, int gap, int jitter, bool snowy)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    uint32_t state = seed;
    int x = tree_width(max_size);
    for (;;) {
        state = rng_hash(state + 0x9e3779b9u);
        const int size = min_size + (int)((state >> 12) % (uint32_t)(max_size - min_size + 1));
        const int look = (int)((state >> 20) % (uint32_t)TREE_LOOKS);
        const int w = tree_width(size) + 2 * TREE_PAD_X;
        if (x + w >= STRIP_W - tree_width(max_size)) {
            break;
        }
        tree_paint(s, x, BACKDROP_HORIZON_Y - TREE_PAD_TOP - tree_height(size), size, look, snowy);
        x += w + gap + (int)((state >> 4) % (uint32_t)jitter);
    }
    return s;
}

static SDL_Surface *paint_far_pines(void)
{
    SDL_Surface *s = paint_tree_row(0x7f0e5a11u, 0, 2, 4, 14, true);
    if (s != NULL) {
        haze_strip(s, FAR_HAZE_RGB, FAR_HAZE_PERCENT);
    }
    return s;
}

static SDL_Surface *paint_near_pines(void)
{
    SDL_Surface *s = paint_tree_row(0x9e3779b9u, 3, 7, 38, 90, true);
    if (s != NULL) {
        haze_strip(s, FAR_HAZE_RGB, NEAR_HAZE_PERCENT);
    }
    return s;
}

/* ---- The yetis ---------------------------------------------------------------------------------------- */

#define YETI_W 12
#define YETI_H 18

/* Two frames of a walking yeti, facing right: K outline, W fur, g fur in shade, F the blue-grey face, E eyes. */
static const char *const k_yeti[2][YETI_H] = {
    { "....KKKK....", "...KWWWWK...", "..KWWWWWWK..", "..KWFFFFWK..", "..KWFEFEWK..", "..KWFFFFWK..",
      "...KWWWWK...", "..KWWWWWWK..", ".KWWWWWWWWK.", "KWWgWWWWgWWK", "KWWgWWWWgWWK", ".KWWWWWWWWK.",
      ".KWWWWWWWWK.", "..KWWggWWK..", "..KWWKKWWK..", "..KWK..KWK..", ".KKWK..KWKK.", ".KKK....KKK." },
    { "....KKKK....", "...KWWWWK...", "..KWWWWWWK..", "..KWFFFFWK..", "..KWFEFEWK..", "..KWFFFFWK..",
      "...KWWWWK...", "..KWWWWWWK..", ".KWWWWWWWWK.", ".KgWWWWWWgK.", ".KgWWWWWWgK.", ".KWWWWWWWWK.",
      ".KWWWWWWWWK.", "..KWWggWWK..", "..KWWKKWWK..", "...KWKKWK...", "...KKK.KKK..", "............" }
};

/* Where yeti `index` is on the far pines' strip at `time`: x along the strip and the way it walks (+1 or -1). */
static void yeti_at(int index, float time, int *x, int *dir)
{
    static const float k_speed[LAKE_YETIS] = { 4.5f, -3.5f, 5.5f };
    static const float k_start[LAKE_YETIS] = { 140.0f, 560.0f, 900.0f };
    const float at = fmodf(k_start[index] + k_speed[index] * time, (float)STRIP_W);
    *x = (int)(at < 0.0f ? at + (float)STRIP_W : at);
    *dir = k_speed[index] < 0.0f ? -1 : 1;
}

static void draw_yetis(SDL_Renderer *renderer, int camera_px, float time, int view_w)
{
    static const uint32_t k_colour[128] = { ['K'] = 0x2b3a5c, ['W'] = 0xf4f8ff, ['g'] = 0xb6cce6, ['F'] = 0x6f8fc0, ['E'] = 0x141a30 };
    const int scrolled = camera_px * YETI_LAYER_PERCENT / 100;
    for (int i = 0; i < LAKE_YETIS; i++) {
        int x;
        int dir;
        yeti_at(i, time, &x, &dir);
        const int feet = BACKDROP_HORIZON_Y - 1;
        const int frame = ((int)(time * 3.0f) + i) % 2;
        int sx = ((x - scrolled) % STRIP_W + STRIP_W) % STRIP_W;
        for (int copy = sx - STRIP_W; copy < view_w; copy += STRIP_W) {
            if (copy + YETI_W < 0) {
                continue;
            }
            for (int py = 0; py < YETI_H; py++) {
                for (int px = 0; px < YETI_W; px++) {
                    const char c = k_yeti[frame][py][dir > 0 ? px : YETI_W - 1 - px];
                    if (c != '.') {
                        fill_square(renderer, k_colour[(int)c], copy + px - YETI_W / 2, feet - YETI_H + py, 1);
                    }
                }
            }
        }
    }
}

/* ---- Creation ---------------------------------------------------------------------------------------- */

enum {
    LAYER_CLOUDS,
    LAYER_FAR_MOUNTAINS,
    LAYER_FAR_MIST,
    LAYER_NEAR_MOUNTAINS,
    LAYER_FAR_PINES,
    LAYER_LOW_MIST,
    LAYER_NEAR_PINES
};

_Static_assert(LAYER_NEAR_PINES + 1 == LAKE_BACKDROP_LAYERS, "layer list mismatch");

bool backdrop_lake_create(LakeBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    SDL_Surface *sky = paint_sky(view_w, &bd->sun_x, &bd->sun_y);
    bd->sky = paint_texture(renderer, sky);
    const bool ok = bd->sky != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_CLOUDS], renderer, backdrop_build_clouds(&k_clouds, 0xc10bu), 4, 2.2f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MOUNTAINS], renderer,
                            backdrop_build_mountains(&k_far_range, BACKDROP_FAR_STRIP_W), 9, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MIST], renderer,
                            backdrop_build_mist(BACKDROP_HORIZON_Y - 18, 22, 0xd6e8fa, 150, 0.4f), 14, 3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_MOUNTAINS], renderer,
                            backdrop_build_mountains(&k_near_range, BACKDROP_NEAR_STRIP_W), 20, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_PINES], renderer, paint_far_pines(), YETI_LAYER_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_LOW_MIST], renderer,
                            backdrop_build_mist(BACKDROP_HORIZON_Y - 6, 13, 0xeaf4fd, 130, 2.0f), 44, -2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_PINES], renderer, paint_near_pines(), 58, 0.0f);
    if (!ok) {
        backdrop_lake_destroy(bd);
    }
    return ok;
}

void backdrop_lake_destroy(LakeBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int i = 0; i < LAKE_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_lake_draw(SDL_Renderer *renderer, const LakeBackdrop *bd, const Lighting *lighting, int camera_px,
                        float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    lighting_glow(renderer, lighting, GLOW_MOON, bd->sun_x, bd->sun_y, (int)(120.0f + 14.0f * sinf(time * 0.6f)));
    for (int i = 0; i < LAKE_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
        if (i == LAYER_FAR_PINES) {
            draw_yetis(renderer, camera_px, time, bd->view_w);       /* walking along the far pines, behind the low mist */
        }
    }
}
