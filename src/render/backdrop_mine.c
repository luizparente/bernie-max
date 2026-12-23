/*
 * backdrop_mine.[ch] - The scenery behind Abandoned Mine (see backdrop_mine.h).
 */
#include "render/backdrop_mine.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define STRIP_W BACKDROP_STRIP_W
#define HORIZON BACKDROP_HORIZON_Y
#define TWO_PI 6.2831853f

/* The near-black of a cavern: the top as dark as it gets, the floor line a cold slate haze. */
static const uint32_t k_sky[] = { 0x020305, 0x03050a, 0x05080f, 0x070b14, 0x0a101b, 0x0e1522, 0x131c2c, 0x1a2538 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x05080f, 0x03050a, 0x020306, 0x010204 };

#define ROCK_LIT   0x3a4658     /* the light is from the upper right: the right-hand faces catch what there is */
#define ROCK       0x232c3a
#define ROCK_DARK  0x141a25
#define ROCK_INK   0x0a0d14
#define TIMBER_LIT 0x5e4a30
#define TIMBER     0x3d3020
#define TIMBER_DARK 0x241b12
#define GOLD       0xd9b44a
#define GOLD_DIM   0x8a6f2c
#define GOLD_HOT   0xfbe08a
#define RAIL       0x56606e

#define SHAFT_X 380             /* the thin shaft of light on the far strip */

static SDL_Surface *paint_sky(int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    return s;
}

/* How far the ceiling hangs down at strip column x (px): sums of sines whose periods divide the strip, so it wraps without a seam. */
static float ceiling(int x, int width, float base)
{
    const float u = TWO_PI * (float)x / (float)width;
    return base + 10.0f * sinf(u * 3.0f + 0.4f) + 6.0f * sinf(u * 7.0f + 1.9f) + 3.0f * sinf(u * 19.0f + 3.3f);
}

/* The far strip: the ceiling lost in blackness, stalactites hanging from it, a scatter of gold-vein glimmers, and the thin pale shaft of light from a hole in it. */
static SDL_Surface *paint_far(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < STRIP_W; x++) {
        const int hang = (int)ceiling(x, STRIP_W, 34.0f);
        for (int y = 0; y < hang; y++) {
            const int depth = hang - y;
            paint_put(s, x, y, depth < 2 ? ROCK : (depth < 6 ? ROCK_DARK : 0x07090e), 255);
        }
        if (hash2(x, 11, 0x57a1u) % 23u == 0) {                                      /* a stalactite, long and thin */
            const int len = 6 + (int)(hash2(x, 12, 0x57a1u) % 22u);
            for (int k = 0; k < len; k++) {
                const int w = k < len / 3 ? 1 : 0;
                paint_put(s, x, hang + k, k > len - 3 ? ROCK : ROCK_DARK, 255);
                if (w) {
                    paint_put(s, x + 1, hang + k, ROCK_DARK, 255);
                }
            }
        }
    }
    for (int i = 0; i < 70; i++) {                                                   /* gold-vein glimmers in the dark, far off: single pixels, a few in pairs */
        const uint32_t h = hash2(i, 0x6017, 0xa11du);
        const int x = (int)(h % (uint32_t)STRIP_W);
        const int y = 4 + (int)((h >> 12) % 70u);
        paint_put(s, x, y, i % 5 == 0 ? GOLD : GOLD_DIM, 255);
        if (i % 4 == 0) {
            paint_put(s, x + 1, y + 1, GOLD_DIM, 255);
        }
    }
    for (int y = 0; y < HORIZON - 30; y++) {                                         /* the shaft: a thin pale cone from the hole in the ceiling, fading as every glow does (soft_glow.h), toward the floor too */
        const float u = (float)y / (float)(HORIZON - 30);
        const int half = 1 + (int)(u * 6.0f);
        for (int dx = -half; dx <= half; dx++) {
            const float edge = 1.0f - (float)abs(dx) / (float)(half + 1);
            const int alpha = soft_glow_alpha(edge * (1.0f - u * 0.7f), 210.0f, SHAFT_X + dx, y);
            uint32_t under;
            int under_alpha;
            if (alpha > 0 && paint_get(s, SHAFT_X + dx, 18 + y, &under, &under_alpha)) {
                paint_put(s, SHAFT_X + dx, 18 + y, soft_glow_add_rgb(under, 0xc8d6e4u, alpha), under_alpha > alpha ? under_alpha : alpha);
            }
        }
    }
    return s;
}

/* One timber frame: two posts and a cap beam, with a brace each side, dim and weathered, standing on the floor line. */
static void paint_frame(SDL_Surface *s, int cx, int height, int span)
{
    for (int y = 0; y < height; y++) {
        for (int side = -1; side <= 1; side += 2) {
            const int x = cx + side * span / 2;
            paint_put(s, x - 2, HORIZON - y, TIMBER_DARK, 255);
            paint_put(s, x - 1, HORIZON - y, TIMBER, 255);
            paint_put(s, x, HORIZON - y, y % 9 == 4 ? TIMBER : TIMBER_LIT, 255);
            paint_put(s, x + 1, HORIZON - y, TIMBER_LIT, 255);
        }
    }
    for (int dx = -span / 2 - 5; dx <= span / 2 + 5; dx++) {                          /* the cap beam */
        for (int k = 0; k < 4; k++) {
            paint_put(s, cx + dx, HORIZON - height - k, k == 0 ? TIMBER_LIT : (k == 3 ? TIMBER_DARK : TIMBER), 255);
        }
    }
    for (int k = 0; k < 9; k++) {                                                    /* the braces */
        paint_put(s, cx - span / 2 + 2 + k, HORIZON - height + 1 + k, TIMBER, 255);
        paint_put(s, cx + span / 2 - 2 - k, HORIZON - height + 1 + k, TIMBER, 255);
    }
}

/* The middle strip: timber frames and arches receding, old rail lines along the foot of them (two rails and the sleepers), a dead lamp or two hanging from a cap beam. */
static SDL_Surface *paint_mid(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int i = 0; i < STRIP_W / 96; i++) {
        const uint32_t h = hash2(i, 0x77, 0xf4a3u);
        const int cx = i * 96 + 24 + (int)(h % 40u);
        paint_frame(s, cx, 70 + (int)((h >> 8) % 14u), 46 + (int)((h >> 14) % 12u));
        if (i % 3 == 1) {
            const int len = 8 + (int)((h >> 20) % 10u);                              /* a dead lamp on a chain */
            for (int k = 0; k < len; k++) {
                paint_put(s, cx, HORIZON - 70 - 4 + k, RAIL, 255);
            }
            paint_rect(s, cx - 2, HORIZON - 70 - 4 + len, 5, 6, ROCK, 255);
            paint_put(s, cx, HORIZON - 70 - 3 + len, ROCK_INK, 255);
        }
    }
    for (int x = 0; x < STRIP_W; x++) {                                              /* the rails, a few px over the floor line, with sleepers every 12 px */
        paint_put(s, x, HORIZON - 3, RAIL, 255);
        paint_put(s, x, HORIZON - 2, ROCK_DARK, 255);
        if (x % 12 < 3) {
            paint_put(s, x, HORIZON - 1, TIMBER_DARK, 255);
            paint_put(s, x, HORIZON, TIMBER_DARK, 255);
        }
    }
    return s;
}

/* The near strip: dark pillars of rock with stalactites, walls with gold hairline cracks, and rusted tools leaning on them. */
static SDL_Surface *paint_near(void)
{
    const int width = BACKDROP_NEAR_STRIP_W;
    SDL_Surface *s = paint_surface(width, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int i = 0; i < 5; i++) {                                                    /* the pillars */
        const uint32_t h = hash2(i, 0x33, 0x9111u);
        const int cx = 40 + i * 140 + (int)(h % 40u);
        const int w = 14 + (int)((h >> 8) % 12u);
        for (int y = 0; y < HORIZON; y++) {
            const int bulge = (int)(3.0f * sinf((float)y * 0.09f + (float)i));
            for (int dx = -w / 2 - bulge; dx <= w / 2 + bulge; dx++) {
                const bool lit_edge = dx > w / 2 + bulge - 3;
                uint32_t rgb = lit_edge ? ROCK_LIT : (dx < -w / 2 - bulge + 2 ? ROCK_INK : ROCK);
                if (hash2(cx + dx, y / 2, 0x1ceu) % 13u == 0) {
                    rgb = rgb_mix(rgb, ROCK_DARK, 120);
                }
                paint_put(s, cx + dx, y, rgb, 255);
            }
        }
        for (int k = 0; k < 14; k++) {                                               /* a hairline of gold down the face, now and then broken */
            if (hash2(i, k, 0xc4acu) % 5u != 0) {
                paint_put(s, cx + 1 + (k % 3), 20 + (int)((h >> 14) % 50u) + k * 2, k % 4 == 0 ? GOLD_HOT : GOLD, 255);
            }
        }
        const int tool = cx + w / 2 + 3;                                             /* a pickaxe leaning against it */
        for (int k = 0; k < 20; k++) {
            paint_put(s, tool - k / 5, HORIZON - k, TIMBER_LIT, 255);
        }
        for (int k = -4; k <= 4; k++) {
            paint_put(s, tool - 4 + k, HORIZON - 21 + (k * k) / 6, RAIL, 255);
        }
    }
    for (int x = 0; x < width; x++) {                                                /* stalactites dangling from the roof, long, at the edges of the light */
        const int hang = (int)ceiling(x, width, 16.0f) / 2;
        for (int y = 0; y < hang; y++) {
            paint_put(s, x, y, ROCK_INK, 255);
        }
        if (hash2(x, 5, 0xd41au) % 31u == 0) {
            const int len = 10 + (int)(hash2(x, 6, 0xd41au) % 26u);
            for (int k = 0; k < len; k++) {
                paint_put(s, x, hang + k, k > len - 4 ? ROCK : ROCK_DARK, 255);
                if (k < len / 2) {
                    paint_put(s, x + 1, hang + k, ROCK_INK, 255);
                    paint_put(s, x - 1, hang + k, ROCK_DARK, 255);
                }
            }
        }
    }
    return s;
}

/* ---- Creation ---------------------------------------------------------------------------------------- */

enum { LAYER_FAR, LAYER_MID, LAYER_NEAR };

_Static_assert(LAYER_NEAR + 1 == MINE_BACKDROP_LAYERS, "layer list mismatch");

#define FAR_PERCENT 8
#define MID_PERCENT 24
#define NEAR_PERCENT 52

bool backdrop_mine_create(MineBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->shaft_x = SHAFT_X;
    bd->sky = paint_texture(renderer, paint_sky(view_w));
    const bool ok = bd->sky != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_FAR], renderer, paint_far(), FAR_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MID], renderer, paint_mid(), MID_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR], renderer, paint_near(), NEAR_PERCENT, 0.0f);
    if (!ok) {
        backdrop_mine_destroy(bd);
    }
    return ok;
}

void backdrop_mine_destroy(MineBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int i = 0; i < MINE_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_mine_draw(SDL_Renderer *renderer, const MineBackdrop *bd, int camera_px, float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    for (int i = 0; i < MINE_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
    }
    /* Dust turning in the shaft of light, wherever the far strip has scrolled to: a few motes, drifting down and sideways, in whole pixels. */
    const ParallaxLayer *far = &bd->layers[LAYER_FAR];
    const int scrolled = camera_px * far->speed_percent / 100;
    int x = ((bd->shaft_x - scrolled) % far->width + far->width) % far->width;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (; x < bd->view_w + 12; x += far->width) {
        for (int i = 0; i < 9; i++) {
            const float t = time * (6.0f + (float)(i % 4)) + (float)i * 31.0f;
            const int y = 20 + (int)fmodf(t, (float)(HORIZON - 40));
            const int dx = (int)(sinf(t * 0.07f + (float)i) * (2.0f + (float)y * 0.03f));
            SDL_SetRenderDrawColor(renderer, 150, 170, 190, 255);
            SDL_RenderDrawPoint(renderer, x + dx, y);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
