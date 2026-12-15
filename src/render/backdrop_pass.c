/*
 * backdrop_pass.[ch] - The scenery behind Blizzard Pass (see backdrop_pass.h).
 */
#include "render/backdrop_pass.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_aurora.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define TWO_PI 6.2831853f
#define STRIP_W BACKDROP_STRIP_W
#define HORIZON BACKDROP_HORIZON_Y

/* Midnight: the top of the sky nearly black navy, the horizon a cold indigo glow. */
static const uint32_t k_sky[] = { 0x03060f, 0x050a1a, 0x070e24, 0x0a1430, 0x0e1c3e, 0x14274d, 0x1d3560, 0x2a4673, 0x3a5a86 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x050a18, 0x070f22, 0x0a1630, 0x0e1e40 };

static const BackdropRange k_far_range = { 40, 88, 52, 18, 34, 56, 0x2e4478, 0x1d2f5a, 0x41609a, 0xdbe8ff, 0x93aedd, 0x7e31u, 20 };

#define MOON_R 30
#define MOON_X_NUM 206          /* of MIN_SCREEN_W: where the forest's moon is, at any width */
#define MOON_Y 44

/* The moon: a huge pale disc, lit from the upper right, with maria and craters, a bright rim on the lit side and a halo that dithers out into the sky. */
static void paint_moon(SDL_Surface *s, int cx, int cy)
{
    backdrop_paint_halo(s, cx, cy, 70, 0xa9c4ff);
    for (int dy = -MOON_R; dy <= MOON_R; dy++) {
        for (int dx = -MOON_R; dx <= MOON_R; dx++) {
            const float d2 = (float)(dx * dx + dy * dy);
            if (d2 > (float)(MOON_R * MOON_R)) {
                continue;
            }
            const float lit = ((float)dx * 0.55f - (float)dy * 0.55f) / (float)MOON_R;          /* the light from the upper right */
            const int tone = clampi((int)((lit + 1.0f) * 2.0f), 0, 3);
            static const uint32_t k_tone[4] = { 0xb9c8e6, 0xd0dcf2, 0xe6eefb, 0xf7faff };
            uint32_t rgb = k_tone[tone];
            const uint32_t h = hash2(dx / 2, dy / 2, 0x300du);
            if (h % 23u < 3u && d2 < (float)((MOON_R - 3) * (MOON_R - 3))) {
                rgb = rgb_mix(rgb, 0x7d90b8, 120);                  /* a sea: darker patches */
            }
            if (d2 > (float)((MOON_R - 1) * (MOON_R - 1)) && lit > 0.0f) {
                rgb = 0xffffff;                                     /* the rim the light catches */
            }
            paint_put(s, cx + dx, cy + dy, rgb, 255);
        }
    }
    static const int k_crater[5][3] = { { -9, -6, 5 }, { 7, 8, 4 }, { -4, 12, 3 }, { 12, -9, 3 }, { -15, 6, 3 } };
    for (int i = 0; i < 5; i++) {
        for (int dy = -k_crater[i][2]; dy <= k_crater[i][2]; dy++) {
            for (int dx = -k_crater[i][2]; dx <= k_crater[i][2]; dx++) {
                const int d2 = dx * dx + dy * dy;
                if (d2 > k_crater[i][2] * k_crater[i][2]) {
                    continue;
                }
                const bool lit_side = dx - dy > 0;                  /* the far wall of a crater catches the light */
                paint_put(s, cx + k_crater[i][0] + dx, cy + k_crater[i][1] + dy, lit_side ? 0xc3d0ea : 0x8da0c6, 255);
            }
        }
    }
}

static SDL_Surface *paint_sky(PassBackdrop *bd, int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    bd->moon_x = view_w * MOON_X_NUM / MIN_SCREEN_W;
    bd->moon_y = MOON_Y;
    for (int i = 0; i < PASS_STARS; i++) {                          /* the stars: thicker toward the top, a few bright ones */
        const uint32_t h = hash2(i, 0x57a2, 0x9aa1u);
        const int x = (int)(h % (uint32_t)view_w);
        const int y = (int)((h >> 12) % (uint32_t)(HORIZON - 50));
        const float fade = 1.0f - (float)y / (float)(HORIZON - 50);
        if (hash2(i, 3, 0x11u) % 100u > (uint32_t)(40 + (int)(60.0f * fade))) {
            continue;
        }
        const int dx = x - bd->moon_x;
        const int dy = y - bd->moon_y;
        if (dx * dx + dy * dy < 62 * 62) {
            continue;                                               /* the moon's halo swallows them */
        }
        bd->star_x[i] = x;
        bd->star_y[i] = y;
        paint_put(s, x, y, i % 7 == 0 ? 0xffffff : (i % 3 == 0 ? 0xb9cdf4 : 0x7f95c8), 255);
        if (i % 11 == 0) {
            paint_put(s, x - 1, y, 0x6f84b8, 255);
            paint_put(s, x + 1, y, 0x6f84b8, 255);
            paint_put(s, x, y - 1, 0x6f84b8, 255);
            paint_put(s, x, y + 1, 0x6f84b8, 255);
        }
    }
    paint_moon(s, bd->moon_x, bd->moon_y);
    return s;
}

/* ---- Strips that wrap -------------------------------------------------------------------------------- */

/* A rolling ridge's height (px above the horizon) at strip column x: sums of sines whose periods divide the strip, so it wraps without a seam. */
static float ridge(int x, float base, float a1, float a2, float a3)
{
    const float u = TWO_PI * (float)x / (float)STRIP_W;
    return base + a1 * sinf(u * 3.0f + 0.7f) + a2 * sinf(u * 7.0f + 2.1f) + a3 * sinf(u * 17.0f + 4.0f);
}

/* One dead pine, bent by the wind (it leans toward +dir), bare but for tufts of snow on its boughs; a dark silhouette with a rim of moonlight on the side the light is on. */
static void paint_dead_pine(SDL_Surface *s, int x, int base, int height, int dir, uint32_t trunk, uint32_t snow)
{
    for (int y = 0; y < height; y++) {
        const float u = (float)y / (float)height;
        const int bend = (int)(u * u * 7.0f * (float)dir);
        const int w = u < 0.25f ? 2 : 1;
        for (int dx = 0; dx < w; dx++) {
            backdrop_put_wrapped(s, x + bend + dx, base - y, trunk, 255);
        }
        if (y > height / 4 && y % 5 == 2 && y < height - 3) {                    /* a bough every few rows, shorter toward the top, drooping, tufted with snow */
            const int len = 2 + (height - y) * 7 / height;
            const int side = (y / 5) % 2 == 0 ? 1 : -1;
            for (int k = 1; k <= len; k++) {
                const int droop = k / 3;
                backdrop_put_wrapped(s, x + bend + side * k, base - y + droop, trunk, 255);
                if (k % 3 == 0 && side * dir < 1) {
                    backdrop_put_wrapped(s, x + bend + side * k, base - y + droop - 1, snow, 255);
                }
            }
        }
    }
    backdrop_put_wrapped(s, x + (int)(7.0f * (float)dir), base - height, trunk, 255);
}

#define TOWER_X 640
#define TOWER_H 46

/* The ruined watchtower: a stone shaft with a broken top, a stair of rubble, one window burning amber. Returns the window's place. */
static void paint_tower(SDL_Surface *s, int *wx, int *wy)
{
    const uint32_t stone = 0x19234a;
    const uint32_t lit = 0x2b3a6c;
    const int base = HORIZON - 14;
    for (int y = 0; y < TOWER_H; y++) {
        const int w = 8 + y / 14;
        for (int dx = -w; dx <= w; dx++) {
            const int top = y > TOWER_H - 9 && ((dx + w) % 5 < 2 || dx > 3) ? 3 : 0;          /* the broken crown: gaps in the crenellation */
            if (y > TOWER_H - 1 - top) {
                continue;
            }
            const bool joint = y % 6 == 0 || (dx + y / 6 * 3) % 8 == 0;
            uint32_t rgb = dx > w - 3 ? lit : stone;
            if (joint && dx < w - 2) {
                rgb = rgb_mix(rgb, 0x0b1230, 110);
            }
            backdrop_put_wrapped(s, TOWER_X + dx, base - y, rgb, 255);
        }
    }
    for (int dy = 0; dy < 5; dy++) {                                                           /* the window, with a lit sill */
        for (int dx = -1; dx <= 1; dx++) {
            backdrop_put_wrapped(s, TOWER_X + dx, base - 26 - dy, dy < 4 ? 0xffb347 : 0xffe19a, 255);
        }
    }
    backdrop_put_wrapped(s, TOWER_X, base - 25, 0x6a3a12, 255);
    for (int i = 0; i < 18; i++) {                                                             /* rubble about its foot */
        const int dx = -22 + (int)(hash2(i, 1, 0x7ab1u) % 44u);
        const int h = 1 + (int)(hash2(i, 2, 0x7ab1u) % 4u);
        for (int y = 0; y < h; y++) {
            backdrop_put_wrapped(s, TOWER_X + dx, base + 1 - y, y == h - 1 ? 0x3a4c82 : stone, 255);
        }
    }
    *wx = TOWER_X;
    *wy = base - 28;
}

static SDL_Surface *paint_mid(PassBackdrop *bd)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < STRIP_W; x++) {                                          /* the snow walls: a bank of blue-white drifts, lit along their upper right slopes */
        const int top = HORIZON - (int)ridge(x, 16.0f, 5.0f, 3.0f, 1.5f);
        const int next = HORIZON - (int)ridge(x + 1, 16.0f, 5.0f, 3.0f, 1.5f);
        for (int y = top; y <= HORIZON; y++) {
            const int depth = y - top;
            uint32_t rgb = depth < 2 ? (next < top ? 0xe3edff : 0xbccdf0) : (depth < 7 ? 0x6c86c0 : 0x33487f);
            if (depth > 2 && hash2(x / 2, y, 0x51u) % 9u == 0) {
                rgb = rgb_mix(rgb, 0xc6d6f6, 70);                                  /* wind-blown spindrift */
            }
            paint_put(s, x, y, rgb, 255);
        }
    }
    for (int i = 0; i < 11; i++) {                                              /* the bent pines, leaning with the wind (to the left: it blows from the right) */
        const uint32_t h = hash2(i, 0x91, 0xd3adu);
        const int x = 30 + i * 93 + (int)(h % 38u);
        if (x > TOWER_X - 40 && x < TOWER_X + 40) {
            continue;
        }
        const int top = HORIZON - (int)ridge(x, 16.0f, 5.0f, 3.0f, 1.5f);
        paint_dead_pine(s, x, top + 2, 26 + (int)((h >> 8) % 20u), -1, 0x0d1430, 0xcfdcf8);
    }
    paint_tower(s, &bd->tower_x, &bd->tower_y);
    return s;
}

/* How many px the cliff massif rises over the horizon at strip column x (0 between the masses). */
static int cliff_rise(int x, int width)
{
    const float u = TWO_PI * (float)x / (float)width;
    const float massif = sinf(u * 2.0f + 0.4f) + 0.6f * sinf(u * 5.0f + 1.3f);
    return massif > 0.55f ? (int)((massif - 0.55f) * 46.0f) : 0;
}

/* The near cliffs: dark icy rock rising from the horizon in jagged masses, rim-lit on the right, their overhangs hung with icicles; dead trees with pale bones in their boughs between. */
static SDL_Surface *paint_cliffs(void)
{
    const int width = BACKDROP_NEAR_STRIP_W;
    SDL_Surface *s = paint_surface(width, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < width; x++) {
        const int rise = cliff_rise(x, width);
        const int jag = (int)(hash2(x / 3, 7, 0x1ceu) % 5u);
        const int top = HORIZON - 4 - rise - (rise > 0 ? jag : 0);
        for (int y = top; y <= HORIZON; y++) {
            const int depth = y - top;
            uint32_t rgb = depth < 1 ? 0x9fb6e6 : (depth < 4 ? 0x2a3a72 : 0x121a3c);
            if (hash2(x, y / 2, 0x4141u) % 11u == 0) {
                rgb = rgb_mix(rgb, 0x3e5496, 90);                                  /* veins of ice in the rock */
            }
            if (HORIZON - 4 - cliff_rise((x + 1) % width, width) > y + 1 && depth > 1) {
                rgb = rgb_mix(rgb, 0x6a86c8, 140);                                 /* the right-hand faces catch the moon */
            }
            paint_put(s, x, y, rgb, 255);
        }
        if (rise > 6 && hash2(x, 3, 0x1c1cu) % 9u == 0) {                          /* icicles hang from the ledges */
            const int len = 2 + (int)(hash2(x, 4, 0x1c1cu) % 7u);
            for (int k = 0; k < len; k++) {
                paint_put(s, x, top + 8 + (int)(hash2(x, 5, 0x1c1cu) % 14u) + k, k < len - 1 ? 0xaac0ee : 0xe8f0ff, 255);
            }
        }
    }
    for (int i = 0; i < 6; i++) {                                                   /* dead trees with bones */
        const uint32_t h = hash2(i, 0x3e, 0x77e3u);
        const int x = 40 + i * 110 + (int)(h % 50u);
        paint_dead_pine(s, x, HORIZON - 1, 22 + (int)((h >> 8) % 14u), -1, 0x080d22, 0xb7c8ee);
        paint_put(s, x - 2, HORIZON - 14 - (int)((h >> 12) % 8u), 0xe9e3d0, 255);          /* a skull in the boughs */
        paint_put(s, x - 3, HORIZON - 14 - (int)((h >> 12) % 8u), 0xcfc9b6, 255);
    }
    return s;
}

/* ---- Creation ---------------------------------------------------------------------------------------- */

enum { LAYER_FAR_PEAKS, LAYER_HAZE, LAYER_SNOW_WALLS, LAYER_MIST, LAYER_CLIFFS };

_Static_assert(LAYER_CLIFFS + 1 == PASS_BACKDROP_LAYERS, "layer list mismatch");

#define MID_PERCENT 24
#define CLIFF_PERCENT 52

bool backdrop_pass_create(PassBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_sky(bd, view_w));
    bd->aurora = backdrop_aurora_make(renderer, view_w);
    const bool ok = bd->sky != NULL && bd->aurora != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_PEAKS], renderer, backdrop_build_mountains(&k_far_range, BACKDROP_FAR_STRIP_W), 8, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_HAZE], renderer, backdrop_build_mist(HORIZON - 24, 24, 0x3d5a94, 90, 0.2f), 12, 2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_SNOW_WALLS], renderer, paint_mid(bd), MID_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST], renderer, backdrop_build_mist(HORIZON - 7, 14, 0x8aa4d8, 80, 1.4f), 40, -3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_CLIFFS], renderer, paint_cliffs(), CLIFF_PERCENT, 0.0f);
    if (!ok) {
        backdrop_pass_destroy(bd);
    }
    return ok;
}

void backdrop_pass_destroy(PassBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->aurora != NULL) {
        SDL_DestroyTexture(bd->aurora);
    }
    for (int i = 0; i < PASS_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_pass_draw(SDL_Renderer *renderer, const PassBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    backdrop_aurora_draw(renderer, bd->aurora, bd->view_w, 10, 10, 34, time);                   /* a mild shimmer: the sky is the moon's */
    lighting_glow(renderer, lighting, GLOW_MOON, bd->moon_x, bd->moon_y, (int)(150.0f + 12.0f * sinf(time * 0.5f)));
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);                                    /* the stars that twinkle */
    for (int i = 0; i < PASS_STARS; i += 4) {
        if (bd->star_x[i] != 0 && sinf(time * (1.2f + (float)(i % 5) * 0.4f) + (float)i) > 0.55f) {
            SDL_SetRenderDrawColor(renderer, 170, 190, 255, 255);
            SDL_RenderDrawPoint(renderer, bd->star_x[i] - 1, bd->star_y[i]);
            SDL_RenderDrawPoint(renderer, bd->star_x[i] + 1, bd->star_y[i]);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    for (int i = 0; i < PASS_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
        if (i == LAYER_SNOW_WALLS) {                                                            /* the tower's window burns, wherever its strip has scrolled to */
            const ParallaxLayer *layer = &bd->layers[i];
            const int scrolled = camera_px * layer->speed_percent / 100;
            int x = ((bd->tower_x - scrolled) % layer->width + layer->width) % layer->width;
            for (; x < bd->view_w + 40; x += layer->width) {
                if (x > -40) {
                    lighting_glow(renderer, lighting, GLOW_WARM, x, bd->tower_y, (int)(120.0f + 18.0f * sinf(time * 2.3f + (float)x * 0.01f)));
                }
            }
        }
    }
}
