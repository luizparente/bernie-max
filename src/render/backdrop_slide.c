/*
 * backdrop_slide.[ch] - The scenery behind Glacier Slide (see backdrop_slide.h).
 */
#include "render/backdrop_slide.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/backdrop_parts.h"
#include "render/paint.h"
#include "render/soft_glow.h"

/* Icy blue overhead to sunrise coral at the horizon. */
static const uint32_t k_sky[] = { 0x3b78d4, 0x5a93e0, 0x7cabea, 0x9cc1f0, 0xbcd4f2, 0xdbdff2, 0xf4dcec, 0xffd6d0, 0xffcdb4 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))

static const uint32_t k_depths[4] = { 0xe8c9d4, 0xf0d6dc, 0xf6e4ea, 0xfcf2f6 };

static const uint32_t k_sun[4] = { 0xff8a5c, 0xffab70, 0xffcf94, 0xffeec8 };

static const BackdropClouds k_pink = { 0xfff0f4, 0xffc4d0, 0xe898b4, 225, 130, 4, 26, 52 };

/* Far peaks: snow lit coral on the sun's side, blue in the shade, a rose haze at the foot. */
static const BackdropRange k_peaks = { 90, 100, 62, 22, 44, 56, 0xe9a8b8, 0x7b8fcb, 0xf4cbd2, 0xfff4f0, 0xb8c6ee, 0x5d11u, 40 };

static const BackdropPine k_far_pine = { 0x3a3c66, 0x4d6fa0, 0x7fa0cc, 0xeef4ff };
static const BackdropPine k_near_pine = { 0x2b2a4a, 0x2c5a6c, 0x4a8a8a, 0xf4f9ff };


enum { LAYER_CLOUDS, LAYER_PEAKS, LAYER_LAKE, LAYER_MIST, LAYER_FAR_PINES, LAYER_NEAR_PINES };

_Static_assert(LAYER_NEAR_PINES + 1 == SLIDE_BACKDROP_LAYERS, "layer list mismatch");

static SDL_Surface *paint_sky(int view_w, int *sun_x, int *sun_y)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    *sun_x = view_w * 206 / MIN_SCREEN_W;           /* upper right, where the light of every stage comes from */
    *sun_y = BACKDROP_HORIZON_Y - 26;                /* a low sun: just over the peaks */
    backdrop_paint_orb(s, *sun_x, *sun_y, k_sun, false);
    soft_glow_orb(s, *sun_x, *sun_y, BACKDROP_ORB_RADIUS, 0xffd2b0);
    return s;
}

/* A strip with pine silhouettes standing on the horizon line, on a ridge of their own colour. */
static SDL_Surface *paint_pines(uint32_t seed, int gap, int tiers, int tier_h, int base_half, const BackdropPine *colours, uint32_t ridge)
{
    SDL_Surface *s = paint_surface(BACKDROP_STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < s->w; x++) {                /* the ridge's own line under the trees: a gentle swell */
        const int top = BACKDROP_HORIZON_Y - 2 + (int)(2.5f * sinf((float)x * 6.2831853f * 3.0f / (float)s->w) + 1.5f * sinf((float)x * 6.2831853f * 7.0f / (float)s->w));
        paint_rect(s, x, top, 1, SCREEN_H - top, ridge, 255);
    }
    backdrop_paint_pines(s, seed, gap, gap / 2 + 1, tiers, tier_h, base_half, colours, -1, -1);
    return s;
}

/* A strip with a few still lakes lying in the haze at the foot of the peaks, each edged with a bright line and a glint. */
static SDL_Surface *paint_lake(void)
{
    SDL_Surface *s = paint_surface(BACKDROP_STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    static const int k_x[3] = { 190, 560, 900 };
    static const int k_w[3] = { 120, 84, 140 };
    for (int i = 0; i < 3; i++) {
        for (int dy = 0; dy < 5; dy++) {
            const int half = k_w[i] / 2 - dy * 7;
            const uint32_t rgb = dy == 0 ? 0xdff2ff : dy < 3 ? 0x9fd0ee : 0x78b4e0;
            paint_rect(s, k_x[i] - half, BACKDROP_HORIZON_Y - 8 + dy, half * 2, 1, rgb, 255);
        }
        paint_rect(s, k_x[i] - k_w[i] / 5, BACKDROP_HORIZON_Y - 7, 9, 1, 0xffffff, 255);
    }
    return s;
}

bool backdrop_slide_create(SlideBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_sky(view_w, &bd->sun_x, &bd->sun_y));
    const bool ok = bd->sky != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_CLOUDS], renderer, backdrop_build_clouds(&k_pink, 0x5d01u), 4, 3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_PEAKS], renderer, backdrop_build_mountains(&k_peaks, BACKDROP_FAR_STRIP_W), 8, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_LAKE], renderer, paint_lake(), 11, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 6, 22, 0xfbe4ea, 150, 0.6f), 14, 1.5f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_PINES], renderer, paint_pines(0x5d02u, 12, 3, 5, 5, &k_far_pine, 0x4d6fa0), 22, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_PINES], renderer, paint_pines(0x5d03u, 24, 4, 6, 8, &k_near_pine, 0x2c5a6c), 38, 0.0f);
    if (!ok) {
        backdrop_slide_destroy(bd);
    }
    return ok;
}

void backdrop_slide_destroy(SlideBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int i = 0; i < SLIDE_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_slide_draw(SDL_Renderer *renderer, const SlideBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    (void)lighting;                                     /* its sun's light is painted into the sky (soft_glow.h) */
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    for (int i = 0; i < SLIDE_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
    }
}
