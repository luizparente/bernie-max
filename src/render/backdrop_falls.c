/*
 * backdrop_falls.[ch] - The scenery behind Arctic Falls (see backdrop_falls.h).
 */
#include "render/backdrop_falls.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_aurora.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define STRIP_W BACKDROP_STRIP_W

/* The polar sky, dark overhead to the pink of the low sun at the horizon. */
static const uint32_t k_sky[] = { 0x10305c, 0x16467a, 0x1f6296, 0x2f82ae, 0x58a6c4, 0x8bc6d0, 0xc4dcd8, 0xf0d4c4, 0xf8c8b4 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x0a3a4e, 0x0b4a62, 0x0f5f7c, 0x1b7a96 };
static const uint32_t k_sun[4] = { 0xf29a78, 0xffb48a, 0xffd2a0, 0xfff0d0 };
static const BackdropRange k_far_range = { 60, 84, 52, 22, 36, 64, 0x6fb2c8, 0x3f7f9c, 0xc8dcdc, 0xffffff, 0xb4d8e8, 0x3c91u, 30 };
static const BackdropRange k_near_range = { 21, 64, 28, 10, 16, 44, 0x3f8ca4, 0x246b84, 0x9cc4cc, 0xeafcff, 0x9ccfe0, 0x71d3u, 130 };

#define FALL_X       520        /* the middle of the falls in its strip */
#define FALL_TOP_Y   46         /* where the water goes over the top lip */
#define NOTCH_HALF   40         /* the notch in the cliff the river pours through */

/* The glacier's ramp, from the deep teal of a shaded facet to the pale blue of a lit one. */
static const uint32_t k_facet[6] = { 0x123f58, 0x1a5774, 0x26729a, 0x3790b6, 0x58b2cf, 0x8cd6e4 };

static float smooth01(float t)
{
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

/* Smooth value noise in one dimension: `period` px between random knots, 0..1. */
static float vnoise(int x, int period, uint32_t salt)
{
    const int cell = (x >= 0 ? x : x - period + 1) / period;
    const float f = (float)(x - cell * period) / (float)period;
    const float a = (float)(hash2(cell, 0, salt) % 1000u) / 999.0f;
    const float b = (float)(hash2(cell + 1, 0, salt) % 1000u) / 999.0f;
    return a + (b - a) * smooth01(f);
}

/* The cliff's top at `dx` columns from the falls' middle: a notch for the river, then ragged crags that rise to a shoulder and fall away to the low ice at the strip's ends. */
static int cliff_top(int dx)
{
    const int ax = dx < 0 ? -dx : dx;
    const float shoulder = smooth01((float)(ax - NOTCH_HALF) / 120.0f);                        /* the notch's walls climb */
    const float away = smooth01((float)(ax - 300) / 110.0f);                                    /* and the cliffs sink toward the ends of the strip */
    const float crags = vnoise(dx, 46, 0xc1a6u) * 22.0f + vnoise(dx, 17, 0xc1a7u) * 9.0f + vnoise(dx, 6, 0xc1a8u) * 3.0f;
    const float top = (float)FALL_TOP_Y + shoulder * (30.0f + crags) + away * (float)(BACKDROP_HORIZON_Y - FALL_TOP_Y - 36 - 20);
    return (int)top;
}

/* The half width of the ribbon of water at row `y`: it spreads as it falls. */
static int fall_half_width(int y)
{
    return 26 + (y - FALL_TOP_Y) / 4;
}

/* The rows where the cascade tumbles over a ledge: foam, a shadow under it and mist below. */
static const int k_lips[3] = { FALL_TOP_Y, 88, 124 };

/* One column of glacier cliff: facets (slabs of ice) of 6-15 px each, tone from a hash and from which way the slab faces (the right ones catch the sun), strata lines, a snowy rim, deeper toward the foot. */
static uint32_t cliff_colour(int x, int y, int top, int facet, int edge)
{
    const uint32_t h = hash2(facet, 1, 0xfacu);
    int tone = 1 + (int)(h % 3u);                                                              /* 1..3 */
    tone += (h >> 8) % 2u == 0u ? 1 : 0;                                                       /* a lit slab */
    if (edge < 1) {
        tone -= 1;                                                                             /* a facet's left edge is in its own shade */
    }
    const float depth = clampf((float)(y - top) / (float)(BACKDROP_HORIZON_Y - top + 1), 0.0f, 1.0f);
    tone -= dither_level(depth * 2.4f, x, y);                                                  /* darker toward the foot, in dithered steps */
    const int strata = (y + (int)(h % 13u) + x / 5) % 13;                                    /* (the bands slope, as strata do) */
    if (strata == 0 && y - top > 5) {
        tone -= 1;                                                                             /* a band where the ice laid down a new season */
    }
    if (hash2(x / 2, y / 3, 0x5c4u) % 31u == 0u) {
        tone += 1;                                                                             /* a fleck of light in the glaze */
    }
    tone = tone < 0 ? 0 : (tone > 5 ? 5 : tone);
    uint32_t rgb = k_facet[tone];
    const int snow = 2 + (int)(hash2(x, 0, 0x5a0u) % 4u) + (vnoise(x, 9, 0x5a1u) > 0.5f ? 2 : 0);
    if (y - top < snow) {
        rgb = y - top == 0 ? FALLS_ICE_RIME : (hash2(x, y, 0x5a2u) % 5u == 0u ? FALLS_ICE_LIT : FALLS_ICE_RIME);   /* the snow on the crags */
    }
    return rgb;
}

/* The glacier valley and the falls: faceted cliffs on both sides of a notch, the river pouring through it and tumbling down three tiers, frozen in some columns and flowing in the rest. */
static SDL_Surface *paint_falls(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    int facet = 0;                                                                              /* the slab a column is in, and how far across it */
    int width = 6 + (int)(hash2(0, 0, 0xfacu) % 10u);
    int across = -1;
    for (int x = FALL_X - 420; x < FALL_X + 420; x++) {
        const int dx = x - FALL_X;
        const int top = cliff_top(dx);
        across++;
        if (across >= width) {
            across = 0;
            facet++;
            width = 6 + (int)(hash2(facet, 0, 0xfacu) % 10u);
        }
        for (int y = top; y < BACKDROP_HORIZON_Y; y++) {
            uint32_t rgb = cliff_colour(x, y, top, facet, across);
            if (y == top && dx % 2 == 0) {
                rgb = FALLS_ICE_RIME;
            }
            const int half = fall_half_width(y);
            if (dx > -half && dx < half && y >= FALL_TOP_Y) {
                const int stripe = (x - FALL_X + 400) / 3;                                    /* water runs in streaks 3 px wide */
                const bool frozen = hash2(stripe, 0, 0xf70e2u) % 100u < 34u;
                const int edge = dx <= -half + 1 || dx >= half - 1;
                if (frozen) {                                                                 /* frozen: pale, solid, lit on the right, a few cracks */
                    rgb = dx > half / 3 ? FALLS_ICE_LIT : (dx > -half / 3 ? FALLS_ICE_BASE : FALLS_ICE_SHADE);
                    rgb = hash2(x, y / 4, 0xb1ceu) % 9u == 0u ? FALLS_ICE_RIME : rgb;
                } else {                                                                      /* flowing: white water with dithered streaks */
                    const bool bright = hash2(stripe, y / 5, 0xf10cu) % 3u != 0u;
                    rgb = bright ? FALLS_ICE_RIME : FALLS_ICE_LIT;
                    rgb = dither_level(((float)((x * 5) % 11)) / 11.0f, x, y) ? rgb : rgb_mix(rgb, FALLS_ICE_BASE, 90);
                }
                rgb = edge ? rgb_mix(rgb, FALLS_ICE_DEEP, 150) : rgb;                          /* the wall's shadow on the water's edge */
                for (int t = 1; t < 3; t++) {                                                 /* a lip: a line of foam, and the shadow of the tier under it */
                    if (y == k_lips[t]) {
                        rgb = FALLS_ICE_RIME;
                    } else if (y == k_lips[t] + 1 || y == k_lips[t] + 2) {
                        rgb = rgb_mix(rgb, FALLS_ICE_DEEP, 120);
                    }
                }
            }
            paint_put(s, x, y, rgb, 255);
        }
        for (int t = 1; t < 3; t++) {                                                         /* the mist at the foot of a tier: dithered white over the water and the rock beside it */
            const int foot = k_lips[t] + 12;
            const int reach = fall_half_width(foot) + 14;
            if (dx > -reach && dx < reach) {
                for (int y = foot - 6; y < foot + 8; y++) {
                    const float fade = 1.0f - fabsf((float)(y - foot)) / 8.0f;
                    if (fade > 0.0f && dither_level(fade * (1.0f - (float)abs(dx) / (float)reach), x, y)) {
                        paint_put(s, x, y, FALLS_ICE_RIME, 255);
                    }
                }
            }
        }
    }
    return s;
}

/* The near layer: a low bank of glassy turquoise ice with a white cap and a few boulders of it (the camp's huts and racks are real props standing on the floor, not part of the picture). */
static SDL_Surface *paint_near_ice(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < STRIP_W; x++) {
        const int h = 10 + (int)(8.0f * sinf((float)x * 0.021f) + 6.0f * sinf((float)x * 0.057f + 1.3f)) + (int)(hash2(x / 3, 0, 0x1ce5u) % 5u);
        for (int y = BACKDROP_HORIZON_Y - h; y < BACKDROP_HORIZON_Y; y++) {
            uint32_t rgb = y < BACKDROP_HORIZON_Y - h + 2 ? FALLS_ICE_RIME : (hash2(x, y, 0x77u) % 11u == 0u ? FALLS_ICE_LIT : FALLS_ICE_SHADE);
            rgb = y > BACKDROP_HORIZON_Y - 5 ? rgb_mix(rgb, FALLS_ICE_DEEP, 140) : rgb;
            paint_put(s, x, y, rgb, 255);
        }
    }
    return s;
}

/* Glints that run down the flowing water: a few white dashes per column, falling, wrapping at the foot. */
static void draw_flow(SDL_Renderer *renderer, int camera_px, float time, int view_w)
{
    const int scrolled = camera_px * 14 / 100;
    int sx = ((FALL_X - scrolled) % STRIP_W + STRIP_W) % STRIP_W;
    for (int copy = sx - STRIP_W; copy < view_w + FALL_X; copy += STRIP_W) {
        if (copy + 130 < 0 || copy - 130 > view_w) {
            continue;
        }
        for (int i = 0; i < 26; i++) {
            const int span = BACKDROP_HORIZON_Y - FALL_TOP_Y - 4;
            const int y = FALL_TOP_Y + (int)(fmodf((float)(hash2(i, 0, 0xf10au) % 997u) + time * (46.0f + (float)(i % 5) * 9.0f), (float)span));
            const int half = fall_half_width(y) - 4;
            const int x = copy + ((int)(hash2(i, 1, 0xf10bu) % (uint32_t)(2 * half + 1)) - half);
            if (x >= -2 && x < view_w) {
                fill_square(renderer, FALLS_ICE_RIME, x, y, 1);
                fill_square(renderer, FALLS_ICE_LIT, x, y + 1, 1);
            }
        }
    }
}

enum { LAYER_PEAKS, LAYER_FAR_MIST, LAYER_FALLS, LAYER_NEAR_PEAKS, LAYER_LOW_MIST, LAYER_ICE };
_Static_assert(LAYER_ICE + 1 == FALLS_BACKDROP_LAYERS, "layer list mismatch");

bool backdrop_falls_create(FallsBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    SDL_Surface *sky = paint_surface(view_w, SCREEN_H);
    if (sky != NULL) {
        backdrop_paint_sky(sky, k_sky, SKY_COUNT);
        backdrop_paint_depths(sky, k_depths);
        bd->sun_x = view_w * 206 / MIN_SCREEN_W;                    /* upper right, as the forest's moon is: low, so near the peaks */
        bd->sun_y = 74;
        backdrop_paint_orb(sky, bd->sun_x, bd->sun_y, k_sun, false);
        soft_glow_orb(sky, bd->sun_x, bd->sun_y, BACKDROP_ORB_RADIUS, 0xffc8a8);
    }
    bd->sky = paint_texture(renderer, sky);
    bd->aurora = backdrop_aurora_make(renderer, view_w);
    const bool ok = bd->sky != NULL && bd->aurora != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_PEAKS], renderer, backdrop_build_mountains(&k_far_range, BACKDROP_FAR_STRIP_W), 9, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_MIST], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 18, 22, 0xd8eef0, 140, 0.4f), 12, 3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FALLS], renderer, paint_falls(), 14, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_PEAKS], renderer, backdrop_build_mountains(&k_near_range, BACKDROP_NEAR_STRIP_W), 24, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_LOW_MIST], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 6, 14, 0xeaf8fa, 150, 2.0f), 40, -2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_ICE], renderer, paint_near_ice(), 56, 0.0f);
    if (!ok) {
        backdrop_falls_destroy(bd);
    }
    return ok;
}

void backdrop_falls_destroy(FallsBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->aurora != NULL) {
        SDL_DestroyTexture(bd->aurora);
    }
    for (int i = 0; i < FALLS_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_falls_draw(SDL_Renderer *renderer, const FallsBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    (void)lighting;                                     /* its sun's light is painted into the sky (soft_glow.h) */
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    backdrop_aurora_draw(renderer, bd->aurora, bd->view_w, 110, 60, 110, time);                  /* mild: it is a sunny sky */
    for (int i = 0; i < FALLS_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
        if (i == LAYER_FALLS) {
            draw_flow(renderer, camera_px, time, bd->view_w);
        }
    }
}
