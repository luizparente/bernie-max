/*
 * backdrop_sky.[ch] - The scenery behind Aurora Ridge (see backdrop_sky.h).
 */
#include "render/backdrop_sky.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/backdrop_aurora.h"
#include "render/backdrop_parts.h"
#include "render/paint.h"
#include "render/soft_glow.h"

/* The lake's day sky (the same blues), and below the horizon not the lake's dark water but the pale tops of a sea of cloud. */
static const uint32_t k_sky[] = { 0x2a62c0, 0x3774d0, 0x4688dd, 0x5c9ce8, 0x76b2f0, 0x92c5f4, 0xb0d8f8, 0xcde8fb, 0xe2f3fe };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))

static const uint32_t k_depths[4] = { 0xa9c4e6, 0xbdd3ee, 0xd3e3f6, 0xeaf3fd };

static const uint32_t k_sun[4] = { 0xf6b93c, 0xffd25c, 0xffe88a, 0xfffbd8 };

/* Clouds: the lake's whites, in three rows of the screen (high, at his height, and the sea below). */
static const BackdropClouds k_high = { 0xffffff, 0xdbe8f8, 0xa3bde2, 235, 140, 4, 22, 44 };
static const BackdropClouds k_mid = { 0xffffff, 0xdbe8f8, 0xa3bde2, 235, 140, 4, 78, 70 };
static const BackdropClouds k_sea_far = { 0xffffff, 0xe6effb, 0xb6cdea, 255, 200, 9, 172, 14 };
static const BackdropClouds k_sea_near = { 0xffffff, 0xdbe8f8, 0xa3bde2, 255, 220, 7, 190, 12 };

/* The foreground: three big clouds a strip in the band the plane flies in (y 42 to 190), mostly solid, so one crossing it hides part of it for a moment. */
static const BackdropClouds k_front = { 0xffffff, 0xeaf2fc, 0xb9d0ec, 232, 160, 3, 56, 110 };
#define FRONT_SIZE_PERCENT 170          /* bigger than the others: they are nearer */
#define FRONT_SPEED_PERCENT 175         /* of the camera: faster than any layer behind */
#define FRONT_DRIFT 36.0f               /* px/s: so they still pass while the plane hovers */

/* The ridge: far peaks, hazy blue with snow, rising out of the sea of cloud. */
static const BackdropRange k_ridge = { 40, 96, 58, 18, 40, 52, 0x9dbbe8, 0x7fa2dc, 0xcfe2f8, 0xffffff, 0xd6e6fa, 0x51a7u, 24 };

#define AURORA_BASE_Y 14
#define AURORA_ALPHA_MIN 16         /* mild: well under the forest night's, so the blue stays blue */
#define AURORA_ALPHA_SPAN 44

enum {
    LAYER_HIGH_CLOUDS,
    LAYER_RIDGE,
    LAYER_MIST,
    LAYER_MID_CLOUDS,
    LAYER_SEA_FAR,
    LAYER_SEA_NEAR
};

_Static_assert(LAYER_SEA_NEAR + 1 == SKY_BACKDROP_LAYERS, "layer list mismatch");

static SDL_Surface *paint_sky(int view_w, int *sun_x, int *sun_y)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    *sun_x = view_w * 206 / MIN_SCREEN_W;           /* the same place as the forest's moon and the lake's sun */
    *sun_y = 38;
    backdrop_paint_orb(s, *sun_x, *sun_y, k_sun, false);
    soft_glow_orb(s, *sun_x, *sun_y, BACKDROP_ORB_RADIUS, 0xfff6d0);
    return s;
}

bool backdrop_sky_create(SkyBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_sky(view_w, &bd->sun_x, &bd->sun_y));
    bd->aurora = backdrop_aurora_make(renderer, view_w);
    const bool ok = bd->sky != NULL && bd->aurora != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_HIGH_CLOUDS], renderer, backdrop_build_clouds(&k_high, 0x51a1u), 5, 3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_RIDGE], renderer, backdrop_build_mountains(&k_ridge, BACKDROP_FAR_STRIP_W), 9, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 14, 26, 0xeaf4fd, 170, 0.8f), 14, 2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MID_CLOUDS], renderer, backdrop_build_clouds(&k_mid, 0x51a2u), 24, 5.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_SEA_FAR], renderer, backdrop_build_clouds(&k_sea_far, 0x51a3u), 40, 3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_SEA_NEAR], renderer, backdrop_build_clouds(&k_sea_near, 0x51a4u), 62, 6.0f) &&
        backdrop_layer_make(&bd->front, renderer, backdrop_build_clouds_sized(&k_front, 0x51a5u, FRONT_SIZE_PERCENT), FRONT_SPEED_PERCENT, FRONT_DRIFT);
    if (!ok) {
        backdrop_sky_destroy(bd);
    }
    return ok;
}

void backdrop_sky_destroy(SkyBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->aurora != NULL) {
        SDL_DestroyTexture(bd->aurora);
    }
    for (int i = 0; i < SKY_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    if (bd->front.texture != NULL) {
        SDL_DestroyTexture(bd->front.texture);
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_sky_draw(SDL_Renderer *renderer, const SkyBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    (void)lighting;                                     /* its sun's light is painted into the sky (soft_glow.h) */
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    backdrop_aurora_draw(renderer, bd->aurora, bd->view_w, AURORA_BASE_Y, AURORA_ALPHA_MIN, AURORA_ALPHA_SPAN, time);
    for (int i = 0; i < SKY_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
    }
}

void backdrop_sky_draw_front(SDL_Renderer *renderer, const SkyBackdrop *bd, int camera_px, float time)
{
    backdrop_layer_draw(renderer, &bd->front, camera_px, time, bd->view_w);
}
