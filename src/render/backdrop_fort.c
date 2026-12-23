/*
 * backdrop_fort.c - The scenery behind the Snow Fort (see backdrop_fort.h).
 */
#include "render/backdrop_fort.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define STRIP_W BACKDROP_STRIP_W
#define HORIZON BACKDROP_HORIZON_Y

/* Twilight: the top of the sky a deep indigo, through violet and rose to a rim of soft pink and peach at the horizon. */
static const uint32_t k_sky[] = { 0x181036, 0x24184e, 0x362470, 0x4e3488, 0x6c4698, 0x9060a0, 0xb878a4, 0xd890a6, 0xeeaaa8, 0xf6c6b0 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x2c2a58, 0x222048, 0x181638, 0x0e0c26 };      /* the dark water of the moat under a gap: lightest at the wall's foot */

static const BackdropRange k_far_range = { 18, 92, 38, 14, 26, 44, 0xb4a8d8, 0x7c6cae, 0xf0c4c8, 0xffffff, 0xd8cef0, 0x5c31u, 30 };

#define MOON_X_NUM 330          /* of MIN_SCREEN_W: where the moon stands, at any width */
#define MOON_Y (HORIZON - 96)

static const uint32_t k_moon[4] = { 0xfffaf0, 0xf0ead8, 0xd6cfe0, 0xaaa4c8 };

static SDL_Surface *paint_sky(FortBackdrop *bd, int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    bd->moon_x = view_w * MOON_X_NUM / MIN_SCREEN_W;
    bd->moon_y = MOON_Y;
    for (int i = 0; i < FORT_STARS; i++) {                          /* the first stars, only in the top of the sky */
        const uint32_t h = hash2(i, 0x57a2, 0x1ee7u);
        const int x = (int)(h % (uint32_t)view_w);
        const int y = (int)((h >> 12) % 74u);
        paint_put(s, x, y, i % 5 == 0 ? 0xfff4ff : 0xb8aae0, 255);
        if (i % 9 == 0) {
            paint_put(s, x + 1, y, 0x8c78c0, 255);
            paint_put(s, x, y + 1, 0x8c78c0, 255);
        }
    }
    backdrop_paint_orb(s, bd->moon_x, bd->moon_y, k_moon, true);
    soft_glow_orb(s, bd->moon_x, bd->moon_y, BACKDROP_ORB_RADIUS, 0xb8a0c8);
    return s;
}

/* ---- Strips that wrap -------------------------------------------------------------------------------------------- */

static void fill(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb)
{
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            backdrop_put_wrapped(s, x + dx, y + dy, rgb, 255);
        }
    }
}

/* A banner on a pole: red cloth with a swallow tail that streams to the left (the wind), a gold trim and a dark pole. */
static void paint_banner(SDL_Surface *s, int x, int top, int w, int h, uint32_t cloth, uint32_t trim, uint32_t pole)
{
    fill(s, x, top, 1, h + 8, pole);
    for (int dx = 1; dx <= w; dx++) {
        const int wave = (int)(1.6f * sinf((float)dx * 0.9f + (float)x));
        const int tail = dx > w - 3 ? (dx - (w - 3)) * 2 : 0;           // the swallow tail's fork
        for (int dy = 0; dy < h - tail; dy++) {
            const bool edge = dy == 0 || dy == h - tail - 1;
            backdrop_put_wrapped(s, x - dx, top + 1 + dy + wave, edge ? trim : (dx % 4 == 0 ? rgb_mix(cloth, 0x000000, 20) : cloth), 255);
        }
    }
}

/* A tower with crenellations on its top, a pitched roof or a flat crown, lit windows and a banner: `body` its colour, `rim` its lit right edge, `glow` the windows. */
static void paint_tower(SDL_Surface *s, int x, int base, int w, int h, int style, uint32_t body, uint32_t rim, uint32_t glow, uint32_t salt)
{
    fill(s, x, base - h, w, h, body);
    fill(s, x + w - 2, base - h, 2, h, rim);                              // lit on the right
    if (style == 0) {                                                      // a crown of merlons
        for (int dx = 0; dx < w; dx += 4) {
            fill(s, x + dx, base - h - 3, 2, 3, body);
            backdrop_put_wrapped(s, x + dx + 1, base - h - 3, rim, 255);
        }
        fill(s, x - 1, base - h - 1, w + 2, 2, body);
    } else {                                                               // a pointed roof, and a spike on it
        const int half = w / 2 + 2;
        for (int dy = 0; dy < half + 4; dy++) {
            const int rowhalf = half - dy * half / (half + 4);
            fill(s, x + w / 2 - rowhalf, base - h - 1 - dy, rowhalf * 2, 1, dy % 3 == 2 ? rim : body);
        }
    }
    const int rows = h / 14;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < (w > 14 ? 2 : 1); c++) {
            if (hash2(r, c, salt) % 3u != 0) {
                const int wx = x + 3 + c * (w > 14 ? w / 2 - 1 : 0);
                const int wy = base - h + 8 + r * 14;
                fill(s, wx, wy, 2, 3, glow);                               // a lit window
                backdrop_put_wrapped(s, wx, wy, 0xfff0b8, 255);
            }
        }
    }
}

static uint32_t tint(uint32_t rgb, int d)
{
    int c[3] = { (int)((rgb >> 16) & 0xffu) + d, (int)((rgb >> 8) & 0xffu) + d, (int)(rgb & 0xffu) + d };
    for (int i = 0; i < 3; i++) {
        c[i] = c[i] < 0 ? 0 : (c[i] > 255 ? 255 : c[i]);
    }
    return ((uint32_t)c[0] << 16) | ((uint32_t)c[1] << 8) | (uint32_t)c[2];
}

/* The masonry of a tall wall: ashlar blocks 12 px long in staggered courses, each a shade of its own (the light picks some out), a vertical joint between them; never one flat colour. */
static void paint_masonry(SDL_Surface *s, int x, int base, int w, int h, uint32_t body, uint32_t mortar)
{
    for (int course = 0; course * 6 < h; course++) {
        const int y0 = base - h + course * 6;
        const int offset = (course % 2) * 6;
        for (int bx = -offset; bx < w; bx += 12) {
            const uint32_t v = hash2(x + bx, course, 0x5107u) % 4u;
            const int shade = v == 0 ? 7 : (v == 1 ? -5 : (v == 2 ? 3 : 0));
            for (int dy = 1; dy < 6 && y0 + dy < base; dy++) {
                for (int dx = 1; dx < 12; dx++) {
                    if (bx + dx >= 0 && bx + dx < w) {
                        backdrop_put_wrapped(s, x + bx + dx, y0 + dy, dy == 1 ? tint(body, shade + 4) : tint(body, shade), 255);     // a lit top edge on every block
                    }
                }
            }
            if (bx >= 0) {
                for (int dy = 1; dy < 6; dy++) {
                    backdrop_put_wrapped(s, x + bx, y0 + dy, mortar, 255);
                }
            }
        }
    }
}

/* An arrow slit: a narrow dark loop with an arched top, a lantern burning inside (hot at the middle, amber at the ends) and the wall round its right edge lit by it. */
static void paint_slit(SDL_Surface *s, int x, int top, uint32_t glow)
{
    fill(s, x - 1, top + 1, 4, 13, 0x120c24);                              // the dark loop...
    fill(s, x, top, 2, 1, 0x120c24);                                       // ...with its arched top
    for (int dy = 0; dy < 11; dy++) {
        const uint32_t c = dy > 3 && dy < 8 ? 0xfff0b8 : glow;             // the flame in it
        fill(s, x, top + 2 + dy, 2, 1, c);
    }
}

/* A lit window: a stone arch, two glowing panes and a leaded cross. */
static void paint_window(SDL_Surface *s, int x, int top, uint32_t glow)
{
    fill(s, x - 1, top + 2, 12, 17, 0x120c24);
    fill(s, x + 1, top, 8, 2, 0x120c24);
    fill(s, x, top + 3, 10, 15, glow);
    fill(s, x + 1, top + 1, 8, 2, glow);
    fill(s, x + 1, top + 3, 8, 3, 0xfff0b8);                               // the hottest part, high in the room
    fill(s, x + 4, top + 1, 2, 17, 0x2a1c44);                              // the mullion...
    fill(s, x, top + 9, 10, 1, 0x2a1c44);                                  // ...and the transom
    fill(s, x - 1, top + 18, 12, 2, 0x8a76b8);                             // the sill, lit
}

/* A wall between towers: a tall flat of masonry with a crenellated top, courses of stone, arrow slits that glow. */
static void paint_wall_run(SDL_Surface *s, int x, int base, int w, int h, uint32_t body, uint32_t rim, uint32_t mortar, uint32_t glow, bool slits)
{
    fill(s, x, base - h, w, h, body);
    if (h > 40) {
        paint_masonry(s, x, base, w, h, body, mortar);
    }
    for (int dx = 0; dx < w; dx += 6) {                                    // merlons
        fill(s, x + dx, base - h - 3, 4, 3, body);
        backdrop_put_wrapped(s, x + dx + 3, base - h - 3, rim, 255);
    }
    for (int dy = 6; dy < h; dy += 6) {                                    // courses
        for (int dx = 0; dx < w; dx++) {
            backdrop_put_wrapped(s, x + dx, base - h + dy, mortar, 255);
        }
    }
    for (int dx = 0; dx < w; dx += 2) {
        backdrop_put_wrapped(s, x + dx, base - h, rim, 255);              // the lit top edge
    }
    if (slits) {
        for (int dx = 8; dx < w - 6; dx += 14) {
            if (h > 40) {
                paint_slit(s, x + dx, base - h + 8, glow);
            } else {
                fill(s, x + dx, base - h + 8, 1, 7, 0x120c24);
                fill(s, x + dx, base - h + 10, 1, 3, glow);                // the lantern inside
            }
        }
    }
}

/* The far towers and curtain walls: pale, violet and low in contrast, with a banner or two. */
static SDL_Surface *paint_far_fort(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    const uint32_t body = 0x5a4a8c;
    const uint32_t rim = 0x9a86c4;
    for (int x = 0; x < STRIP_W; x += 112) {
        const uint32_t h = hash2(x, 0x1f01, 0x88c1u);
        const int tower_h = 40 + (int)(h % 22u);
        paint_wall_run(s, x - 40, HORIZON, 56, 20, body, rim, 0x4e3e80, 0xe8b868, false);
        paint_tower(s, x, HORIZON, 12 + (int)(h >> 8) % 6, tower_h, (int)(h >> 4) % 2, body, rim, 0xe8b868, h);
        if (h % 3u == 0) {
            paint_banner(s, x + 5, HORIZON - tower_h - 14, 7, 6, 0xa02a4c, 0xe8b868, 0x30204e);
        }
    }
    static const uint32_t k_lit_windows[] = { 0xe8b868 };
    soft_glow_lit(s, k_lit_windows, 1, 6, 0xe8b868, 84.0f);
    return s;
}

/* The great fort: the keep and its four towers in the middle distance, banners snapping, windows warm. */
static SDL_Surface *paint_keep_fort(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    const uint32_t body = 0x3e3270;
    const uint32_t rim = 0x8470b0;
    for (int i = 0; i < 3; i++) {
        const int x = 60 + i * 340;
        const uint32_t h = hash2(i, 0x3c22, 0x6d1fu);
        paint_wall_run(s, x - 70, HORIZON, 120, 28, body, rim, 0x30285c, 0xffc860, true);
        paint_wall_run(s, x + 60, HORIZON, 110, 30, body, rim, 0x30285c, 0xffc860, true);
        paint_tower(s, x, HORIZON, 26, 86 + (int)(h % 14u), 0, body, rim, 0xffc860, h);              // the keep
        paint_tower(s, x - 36, HORIZON, 14, 54, 1, body, rim, 0xffc860, h + 1);
        paint_tower(s, x + 44, HORIZON, 14, 62, 1, body, rim, 0xffc860, h + 2);
        paint_banner(s, x + 12, HORIZON - 96 - (int)(h % 14u) - 4, 11, 8, 0xc02a46, 0xffc860, 0x1e1638);
        paint_banner(s, x - 30, HORIZON - 70, 8, 6, 0xc02a46, 0xffc860, 0x1e1638);
    }
    static const uint32_t k_lit_windows[] = { 0xffc860, 0xfff0b8 };
    soft_glow_lit(s, k_lit_windows, 2, 8, 0xffc860, 90.0f);
    return s;
}

/* The near walls: tall ice-block masonry with merlons, arrow slits glowing gold, lit windows and a string course (nothing hangs on them: banners and lamps stand on poles in the fort itself). */
static SDL_Surface *paint_near_walls(void)
{
    const int width = BACKDROP_NEAR_STRIP_W;
    SDL_Surface *s = paint_surface(width, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    const uint32_t body = 0x2a2458;
    const uint32_t rim = 0x6a5aa0;
    for (int i = 0; i < 2; i++) {
        const int x = i * (width / 2);
        const uint32_t h = hash2(i, 0x91b, 0x2d3eu);
        paint_wall_run(s, x + 20, HORIZON, width / 2 - 40, 118 + (int)(h % 14u), body, rim, 0x1e1a44, 0xffcc60, true);
        const int wall_h = 118 + (int)(h % 14u);
        for (int dx = 0; dx < width / 2 - 40; dx++) {                       // a string course half way up: a lit ledge with a shadow under it
            backdrop_put_wrapped(s, x + 20 + dx, HORIZON - wall_h / 2, tint(rim, -20), 255);
            backdrop_put_wrapped(s, x + 20 + dx, HORIZON - wall_h / 2 + 1, tint(body, -12), 255);
        }
        paint_window(s, x + 100, HORIZON - wall_h + 22, 0xe8a84c);
        paint_window(s, x + 262, HORIZON - wall_h + 30, 0xe8a84c);
    }
    static const uint32_t k_lit_windows[] = { 0xffcc60, 0xe8a84c, 0xfff0b8 };
    soft_glow_lit(s, k_lit_windows, 3, 11, 0xffb850, 96.0f);
    return s;
}

/* ---- Creation ------------------------------------------------------------------------------------------------------- */

enum { LAYER_FAR_PEAKS, LAYER_HAZE, LAYER_FAR_FORT, LAYER_KEEP, LAYER_MIST, LAYER_NEAR_WALLS };

_Static_assert(LAYER_NEAR_WALLS + 1 == FORT_BACKDROP_LAYERS, "layer list mismatch");

#define FAR_FORT_PERCENT 16
#define KEEP_PERCENT 32
#define NEAR_WALL_PERCENT 54

bool backdrop_fort_create(FortBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_sky(bd, view_w));
    const bool ok = bd->sky != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_PEAKS], renderer, backdrop_build_mountains(&k_far_range, BACKDROP_FAR_STRIP_W), 8, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_HAZE], renderer, backdrop_build_mist(HORIZON - 22, 22, 0xf0c4d4, 80, 0.2f), 12, 2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_FORT], renderer, paint_far_fort(), FAR_FORT_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_KEEP], renderer, paint_keep_fort(), KEEP_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST], renderer, backdrop_build_mist(HORIZON - 6, 12, 0xe0d0f0, 70, 1.4f), 40, -3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR_WALLS], renderer, paint_near_walls(), NEAR_WALL_PERCENT, 0.0f);
    if (!ok) {
        backdrop_fort_destroy(bd);
    }
    return ok;
}

void backdrop_fort_destroy(FortBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int i = 0; i < FORT_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_fort_draw(SDL_Renderer *renderer, const FortBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    (void)lighting;                                     /* its light is painted into the sky (soft_glow.h) */
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    for (int i = 0; i < FORT_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
    }
}
