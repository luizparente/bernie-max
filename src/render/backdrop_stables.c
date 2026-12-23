/*
 * backdrop_stables.[ch] - The scenery behind Reindeer Stables (see backdrop_stables.h).
 */
#include "render/backdrop_stables.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_aurora.h"
#include "render/backdrop_parts.h"
#include "render/backdrop_stables_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define HORIZON BACKDROP_HORIZON_Y
#define STARS 40

/* Midnight: the top of the sky a deep indigo, paling to a cold blue at the horizon. */
static const uint32_t k_sky[] = { 0x070a1c, 0x0a1030, 0x101a44, 0x182656, 0x223468, 0x2f457c, 0x3f5a90 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x16203a, 0x101a30, 0x0b1326, 0x070d1c };
static const uint32_t k_moon[4] = { 0xf8f4e0, 0xe2dec6, 0xb8b8b2, 0x7e86a2 };
static const BackdropRange k_far_range = { 20, 76, 42, 16, 26, 50, 0x3a4c82, 0x24336a, 0x4d6290, 0xdbe6f8, 0x8da2cc, 0x57a1u, 22 };

#define MOON_X_NUM 288
#define MOON_Y 46

/* The timber, the hay and the lantern: the one palette of the barns. */
#define WALL_DEEP   0x1a1018
#define WALL_DARK   0x2c1a1c
#define WALL        0x4a2a24
#define WALL_LIT    0x6a3c2c
#define ROOF_DARK   0x1c1420
#define ROOF        0x30243a
#define ROOF_LIT    0x4c3c5c
#define SNOW        0xdce8f8
#define SNOW_SHADE  0x9cb0d4
#define AMBER       0xffc45a
#define AMBER_DEEP  0xd88a2c
#define FROST       0xc8dcf0
#define BEAM        0x241410
#define BEAM_LIT    0x4a2e22
#define IRON_HOOK   0x9a9ab4

static void box(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb)
{
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            backdrop_put_wrapped(s, x + dx, y + dy, rgb, 255);
        }
    }
}

static SDL_Surface *paint_sky(StablesBackdrop *bd, int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    for (int i = 0; i < STARS; i++) {
        const uint32_t h = hash2(i, 0x57a2, 0x5eedu);
        paint_put(s, (int)(h % (uint32_t)view_w), (int)((h >> 12) % 96u), i % 5 == 0 ? 0xfff4d0 : (i % 2 ? 0xc8d4f0 : 0x8a9ccc), 255);
    }
    bd->moon_x = view_w * MOON_X_NUM / MIN_SCREEN_W;
    bd->moon_y = MOON_Y;
    backdrop_paint_orb(s, bd->moon_x, bd->moon_y, k_moon, true);
    soft_glow_orb(s, bd->moon_x, bd->moon_y, BACKDROP_ORB_RADIUS, 0x8fb0c4);
    return s;
}

/* A moonlit valley: groves of firs on the far slope in three depths (the farthest darkest), and a village's windows glowing in the dark below them. */
static SDL_Surface *paint_valley(void)
{
    SDL_Surface *s = paint_surface(BACKDROP_STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int tone = 2; tone >= 0; tone--) {                                  /* far groves first, the near ones over them */
        for (int i = 0; i < 16 - tone * 3; i++) {
            const uint32_t h = hash2(i, 0x7ab1 + tone, 0x5f1eu);
            const int x = (int)((uint32_t)i * (uint32_t)BACKDROP_STRIP_W / (uint32_t)(16 - tone * 3)) + (int)(h % 24u);
            const int tall = 26 + (int)((h >> 8) % 20u) - tone * 4;
            stables_paint_fir(s, x, HORIZON - 1 - tone * 2, tall, tone);
            if ((h >> 16) % 3u == 0) {                                          /* a second, smaller one beside it: a grove */
                stables_paint_fir(s, x + 9 + (int)((h >> 20) % 6u), HORIZON - 1 - tone * 2, tall * 2 / 3, tone);
            }
        }
    }
    for (int i = 0; i < 9; i++) {                                           /* a distant village: low roofs under snow, a lit window in each */
        const uint32_t h = hash2(i, 0x7111, 0x4a3bu);
        const int x = 30 + i * (BACKDROP_STRIP_W / 9) + (int)(h % 40u);
        const int w = 14 + (int)((h >> 8) % 8u);
        box(s, x, HORIZON - 12, w, 8, 0x1c1828);
        box(s, x - 1, HORIZON - 14, w + 2, 2, SNOW_SHADE);
        box(s, x + 1, HORIZON - 15, w - 2, 1, SNOW);
        box(s, x + 3 + (int)(h >> 16) % 4, HORIZON - 10, 3, 3, AMBER);
    }
    static const uint32_t k_lit_windows[] = { AMBER };
    soft_glow_lit(s, k_lit_windows, 1, 7, AMBER, 96.0f);
    return s;
}

/* One barn: a timber frame under a snowy gable roof, vertical boards, braced doors, frosted windows glowing lantern amber, and a lantern over the door. `x` is its left edge, `w` its width. */
static void paint_barn(SDL_Surface *s, int x, int w, int tall)
{
    const int base = HORIZON;
    const int top = base - tall;
    box(s, x, top, w, tall, WALL);
    for (int dx = 0; dx < w; dx += 4) {                                     /* the boards: a dark joint, then a lit edge */
        box(s, x + dx, top, 1, tall, WALL_DARK);
        box(s, x + dx + 1, top, 1, tall, WALL_LIT);
    }
    box(s, x, top, w, 2, BEAM);                                             /* the wall plate */
    box(s, x, base - 3, w, 3, BEAM);                                        /* the sill */
    box(s, x, top, 3, tall, BEAM);                                          /* the corner posts, lit on the right */
    box(s, x + w - 3, top, 3, tall, BEAM);
    box(s, x + 2, top + 2, 1, tall - 5, BEAM_LIT);
    for (int dy = 0; dy < 28; dy++) {                                       /* the gable: a roof of two pitches, snow along the ridge */
        const int inset = dy * 2;
        if (inset * 2 >= w) {
            break;
        }
        box(s, x - 3 + inset, top - dy - 1, w + 6 - 2 * inset, 1, dy % 6 == 5 ? ROOF_DARK : ROOF);
        backdrop_put_wrapped(s, x + w + 2 - inset, top - dy - 1, ROOF_LIT, 255);
        if (dy % 2 == 0) {
            box(s, x - 3 + inset, top - dy - 1, 2, 1, SNOW);
        }
    }
    for (int i = 0; i < 2; i++) {                                           /* two windows: a frosted pane in a timber frame, a cross of muntins, glowing */
        const int wx = x + w / 4 + i * (w / 2) - 5;
        const int wy = top + tall / 3;
        box(s, wx - 1, wy - 1, 12, 14, BEAM);
        box(s, wx, wy, 10, 12, AMBER_DEEP);
        box(s, wx + 1, wy + 1, 8, 10, AMBER);
        box(s, wx + 4, wy, 2, 12, BEAM);
        box(s, wx, wy + 5, 10, 2, BEAM);
        box(s, wx + 1, wy + 1, 3, 1, FROST);                                /* frost in the corner of each pane */
        box(s, wx + 6, wy + 7, 3, 1, FROST);
    }
    const int dw = mini(w / 3, 22);
    const int dx = x + w / 2 - dw / 2;
    box(s, dx, base - 22, dw, 22, BEAM);                                    /* the great doors, braced with an X */
    box(s, dx + 2, base - 20, dw - 4, 20, WALL_DARK);
    for (int k = 0; k < 20; k++) {
        backdrop_put_wrapped(s, dx + 2 + k * (dw - 5) / 19, base - 20 + k, BEAM_LIT, 255);
        backdrop_put_wrapped(s, dx + 2 + (19 - k) * (dw - 5) / 19, base - 20 + k, BEAM_LIT, 255);
    }
    box(s, dx + dw / 2 - 1, base - 20, 2, 20, BEAM);
    stables_paint_lantern(s, dx + dw / 2, base - 40);                        /* a lantern over the doors, on an iron bracket and a chain */
    box(s, dx + dw / 2 - 8, base - 44, 9, 2, IRON_HOOK);
    box(s, dx + dw / 2 - 8, base - 44, 2, 6, IRON_HOOK);
    box(s, dx + dw / 2 - 1, base - 43, 1, 4, IRON_HOOK);
    const int hay_w = 10;                                                   /* the hayloft door in the gable, a hoist beam over it, and a weathervane on the ridge */
    const int hay_y = top - 16;
    if (w > 2 * hay_w + 20) {
        box(s, x + w / 2 - hay_w / 2 - 1, hay_y - 1, hay_w + 2, 14, BEAM);
        box(s, x + w / 2 - hay_w / 2, hay_y, hay_w, 12, 0xb8923a);
        box(s, x + w / 2 - hay_w / 2, hay_y, hay_w, 2, 0xe8c860);
        box(s, x + w / 2 - hay_w / 2, hay_y + 6, hay_w, 1, 0x8a6a2a);
        box(s, x + w / 2 - 1, hay_y - 7, 2, 6, BEAM);
        box(s, x + w / 2 - 1, hay_y - 8, 9, 2, BEAM);
        backdrop_put_wrapped(s, x + w / 2 + 8, hay_y - 6, IRON_HOOK, 255);
    }
    stables_paint_foundation(s, x - 2, w + 4, base);                        /* the stone it stands on, going down into the dark of the pit */
}

/* The farm: barns of different heights, a silo and a windmill, spaced along the strip. */
static SDL_Surface *paint_farm(void)
{
    SDL_Surface *s = paint_surface(BACKDROP_STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    paint_barn(s, 40, 96, 54);
    stables_paint_silo(s, 168, 24, HORIZON, 74);
    paint_barn(s, 236, 70, 40);
    stables_paint_windmill(s, 410, HORIZON, 84, 0.38f);
    paint_barn(s, 520, 110, 58);
    stables_paint_silo(s, 654, 22, HORIZON, 62);
    paint_barn(s, 706, 80, 44);
    stables_paint_windmill(s, 890, HORIZON, 76, 0.78f);
    paint_barn(s, 944, 90, 50);
    static const uint32_t k_lit_windows[] = { AMBER, AMBER_DEEP, 0xfff0b0 };
    soft_glow_lit(s, k_lit_windows, 3, 12, AMBER, 96.0f);
    return s;
}

/* The nearest layer: a snowy paddock fence along the floor line. (The lamp posts are not here: they stand on the real floor, in the foreground: draw_stables_lamps.c.) */
static SDL_Surface *paint_posts(void)
{
    const int width = BACKDROP_NEAR_STRIP_W;
    SDL_Surface *s = paint_surface(width, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    stables_paint_fence(s, 8, 150, HORIZON);
    stables_paint_fence(s, 214, 330, HORIZON);
    stables_paint_fence(s, 412, 560, HORIZON);
    stables_paint_fence(s, 626, width - 20, HORIZON);
    return s;
}

/* ---- Creation ------------------------------------------------------------------------------------------------- */

enum { LAYER_PEAKS, LAYER_VALLEY, LAYER_FARM, LAYER_MIST, LAYER_POSTS };

_Static_assert(LAYER_POSTS + 1 == STABLES_BACKDROP_LAYERS, "layer list mismatch");

#define VALLEY_PERCENT 14
#define FARM_PERCENT 34
#define POSTS_PERCENT 56

bool backdrop_stables_create(StablesBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_sky(bd, view_w));
    bd->aurora = backdrop_aurora_make(renderer, view_w);
    const bool ok = bd->sky != NULL && bd->aurora != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_PEAKS], renderer, backdrop_build_mountains(&k_far_range, BACKDROP_FAR_STRIP_W), 8, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_VALLEY], renderer, paint_valley(), VALLEY_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FARM], renderer, paint_farm(), FARM_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST], renderer, backdrop_build_mist(HORIZON - 6, 12, 0x8ea0cc, 64, 1.1f), 40, -3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_POSTS], renderer, paint_posts(), POSTS_PERCENT, 0.0f);
    if (!ok) {
        backdrop_stables_destroy(bd);
    }
    return ok;
}

void backdrop_stables_destroy(StablesBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->aurora != NULL) {
        SDL_DestroyTexture(bd->aurora);
    }
    for (int i = 0; i < STABLES_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_stables_draw(SDL_Renderer *renderer, const StablesBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    (void)lighting;                                     /* its light is painted into the sky (soft_glow.h) */
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    backdrop_aurora_draw(renderer, bd->aurora, bd->view_w, 8, 12, 26, time);                  /* a faint aurora over the valley */
    for (int i = 0; i < STABLES_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
    }
}
