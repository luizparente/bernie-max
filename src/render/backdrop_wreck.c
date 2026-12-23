/*
 * backdrop_wreck.[ch] - The scenery behind the Icebound Wreck (see backdrop_wreck.h).
 */
#include "render/backdrop_wreck.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_aurora.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define TWO_PI 6.2831853f
#define STRIP_W BACKDROP_STRIP_W
#define HORIZON BACKDROP_HORIZON_Y

/* Dawn: the top of the sky a deep teal, through icy blue and pale green to a rim of gold and rose where the sun is coming up. */
static const uint32_t k_sky[] = { 0x10283e, 0x173a52, 0x215068, 0x326982, 0x4a8a98, 0x78b0b4, 0xb2d0bc, 0xe6dcb4, 0xf6c88e, 0xf0a478 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x1c4660, 0x143a52, 0x0e2c42, 0x091f30 };      /* the black bay water under a gap: lightest at the ice's edge */

static const BackdropRange k_far_range = { 36, 80, 40, 14, 24, 46, 0x9ec8d8, 0x6a9cb4, 0xe0d4c0, 0xffffff, 0xcfe6ee, 0x3a77u, 30 };

#define SUN_X_NUM 168           /* of MIN_SCREEN_W: where the sun stands, at any width */
#define SUN_Y (HORIZON - 40)

static const uint32_t k_sun[4] = { 0xfff6d8, 0xffe6a8, 0xffcc82, 0xf2a064 };

static SDL_Surface *paint_sky(WreckBackdrop *bd, int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    bd->sun_x = view_w * SUN_X_NUM / MIN_SCREEN_W;
    bd->sun_y = SUN_Y;
    for (int i = 0; i < WRECK_STARS; i++) {                         /* the last stars of the night, only in the top of the sky */
        const uint32_t h = hash2(i, 0x57a1, 0x9ee1u);
        const int x = (int)(h % (uint32_t)view_w);
        const int y = (int)((h >> 12) % 60u);
        paint_put(s, x, y, i % 4 == 0 ? 0xe6f4ff : 0x9cc0d4, 255);
    }
    backdrop_paint_orb(s, bd->sun_x, bd->sun_y, k_sun, false);
    soft_glow_orb(s, bd->sun_x, bd->sun_y, BACKDROP_ORB_RADIUS, 0xffd9a0);
    return s;
}

/* ---- Strips that wrap ---------------------------------------------------------------------------------------- */

/* A line of pixels from (x0, y0) to (x1, y1), `thick` wide, in a strip (it wraps). */
static void line(SDL_Surface *s, int x0, int y0, int x1, int y1, int thick, uint32_t rgb)
{
    const int steps = (abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0)) + 1;
    for (int i = 0; i <= steps; i++) {
        const int x = x0 + (x1 - x0) * i / steps;
        const int y = y0 + (y1 - y0) * i / steps;
        for (int k = 0; k < thick; k++) {
            backdrop_put_wrapped(s, x + k, y, rgb, 255);
        }
    }
}

/* A torn sail hanging from a yard: a cloth `w` wide and `h` tall under (x, y), its lower edge ragged, a hole or two, lit on its right. */
static void paint_sail(SDL_Surface *s, int x, int y, int w, int h, uint32_t cloth, uint32_t lit, uint32_t salt)
{
    for (int dx = 0; dx < w; dx++) {
        const int rag = (int)(hash2(x + dx, (int)salt, 0x5a11u) % 7u) + (dx % 5 == 0 ? 4 : 0);
        for (int dy = 0; dy < h - rag; dy++) {
            const bool hole = hash2(dx / 3, dy / 3, salt) % 11u == 0 && dy > 3;
            if (hole) {
                continue;
            }
            backdrop_put_wrapped(s, x + dx, y + dy, dx > w - 3 ? lit : (dy % 6 == 5 ? rgb_mix(cloth, 0x0c1c28, 60) : cloth), 255);
        }
    }
}

/* One ship standing in the ice with its masts leaning `lean` px over their height: a hull aground and tilted, masts with their yards and what is left of the sails. */
static void paint_ship(SDL_Surface *s, int x, int base, int scale, int lean, uint32_t body, uint32_t rim, uint32_t salt)
{
    const int hull = 4 * scale;
    for (int dx = -9 * scale; dx <= 9 * scale; dx++) {                      /* the hull: a curved keel, the stern higher than the bow */
        const int rise = dx > 0 ? dx / 3 : 0;
        const int low = (dx * dx) / (9 * scale * 3);
        for (int dy = low; dy < hull + rise; dy++) {
            backdrop_put_wrapped(s, x + dx, base - dy, dx > 9 * scale - 3 ? rim : body, 255);
        }
    }
    for (int m = 0; m < 2; m++) {
        const int mx = x - 3 * scale + m * 6 * scale;
        const int height = (m == 0 ? 18 : 14) * scale;
        line(s, mx, base - hull, mx + lean * height / 20, base - hull - height, 1, body);
        backdrop_put_wrapped(s, mx + 1 + lean * height / 20, base - hull - height, rim, 255);
        const int yx = mx + lean * (height * 2 / 3) / 20;
        const int yy = base - hull - height * 2 / 3;
        line(s, yx - 4 * scale, yy, yx + 4 * scale, yy + lean / 4, 1, body);
        paint_sail(s, yx - 3 * scale, yy + 1, 6 * scale, 6 * scale, body, rim, salt + (uint32_t)m);
    }
}

static SDL_Surface *paint_far_wrecks(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < STRIP_W; x++) {                                     /* a thin shelf of ice along the horizon, lit on its top */
        const int top = HORIZON - 3 + (int)(hash2(x / 7, 1, 0xe1ceu) % 3u);
        for (int y = top; y <= HORIZON; y++) {
            paint_put(s, x, y, y == top ? 0xe6f6fc : (y == top + 1 ? 0xb2d4e2 : 0x5e90a8), 255);
        }
    }
    for (int i = 0; i < 4; i++) {
        const uint32_t h = hash2(i, 0xaa17, 0x77a1u);
        paint_ship(s, 120 + i * 262 + (int)(h % 60u), HORIZON - 2, 1 + (i % 2), (i % 2 ? -5 : 4), 0x2c5266, 0x7eaabc, h);
    }
    return s;
}

/* How far a mast leans (px over its height) at strip column x: they lean this way and that, as masts do in a wreck. */
static int mast_lean(int index)
{
    static const int k_lean[5] = { -14, 10, -6, 16, -10 };
    return k_lean[index % 5];
}

/* The ship's own masts: tall dark spars, leaning, with yards, torn sails in rags, shrouds running down to the deck, and a rim of pale dawn on their right edge. */
static SDL_Surface *paint_masts(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    const uint32_t spar = 0x142a3a;
    const uint32_t rim = 0x8cc0cc;
    const uint32_t cloth = 0x1f3f52;
    for (int i = 0; i < 5; i++) {
        const uint32_t h = hash2(i, 0x6a57, 0x3b0du);
        const int x = 70 + i * 205 + (int)(h % 40u);
        const int height = 98 + (int)((h >> 8) % 26u);
        const int lean = mast_lean(i);
        const int base = HORIZON - 1;
        line(s, x, base, x + lean, base - height, 3, spar);
        line(s, x + 3, base, x + 3 + lean, base - height, 1, rim);                     /* the lit side of the mast */
        for (int y = 0; y < 3; y++) {                                                  /* its yards: two or three, widest low down */
            const int t = 38 + y * 26;
            const int cx = x + lean * t / 100 + 1;
            const int cy = base - height * t / 100;
            const int half = 28 - y * 7;
            line(s, cx - half, cy + (i % 2 ? 2 : -2), cx + half, cy + (i % 2 ? -2 : 2), 2, spar);
            if (y < 2 && (h >> (y + 3)) % 3u != 0) {
                paint_sail(s, cx - half + 3, cy + 1, half * 2 - 6, 17 + y * 6, cloth, 0x4e7a8c, h + (uint32_t)y);
            }
        }
        for (int k = -1; k <= 1; k += 2) {                                             /* shrouds: ropes from the masthead to the deck, a ladder of ratlines */
            const int sx = x + lean * 3 / 4 + k * 4;
            line(s, sx, base - height * 3 / 4, x + k * 26, base - 4, 1, 0x1c3647);
        }
        line(s, x + lean, base - height, x + lean + 6 * (i % 2 ? 1 : -1), base - height - 8, 1, spar);       /* a broken topmast */
    }
    return s;
}

/* The near hull ribs and frozen chains: curved timbers rising out of the ice, black against the dawn with a rim on the right, and a chain hung in a sag between two of them, rimed with frost. */
static SDL_Surface *paint_ribs(void)
{
    const int width = BACKDROP_NEAR_STRIP_W;
    SDL_Surface *s = paint_surface(width, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    const uint32_t timber = 0x0e1c28;
    const uint32_t lit = 0x3c6878;
    int rib_x[4];
    int rib_top[4];
    for (int i = 0; i < 4; i++) {
        const uint32_t h = hash2(i, 0x91b, 0x2d3eu);
        const int x = 40 + i * (width / 4) + (int)(h % 50u);
        const int rise = 54 + (int)((h >> 8) % 34u);
        const int curve = (i % 2 ? -1 : 1) * (14 + (int)((h >> 14) % 12u));
        rib_x[i] = x;
        rib_top[i] = HORIZON - 4 - rise;
        for (int y = 0; y < rise; y++) {                                     /* the rib: a curved timber, thick at its foot, ending in a splintered top */
            const float u = (float)y / (float)rise;
            const int bend = (int)(u * u * (float)curve);
            const int w = 5 - (int)(u * 2.5f);
            for (int dx = 0; dx < w; dx++) {
                const bool edge = dx == w - 1;
                backdrop_put_wrapped(s, x + bend + dx, HORIZON - 4 - y, edge ? lit : timber, 255);
            }
            if (y % 9 == 4) {
                backdrop_put_wrapped(s, x + bend - 1, HORIZON - 4 - y, 0x1d4054, 255);       /* a trenail */
            }
            if (y % 13 == 7 && hash2(i, y, 0xf205u) % 2u == 0) {
                backdrop_put_wrapped(s, x + bend + 1, HORIZON - 4 - y, 0xcfe9f2, 255);       /* a fleck of frost */
            }
        }
        for (int k = 0; k < 4; k++) {                                        /* splinters at its broken end */
            backdrop_put_wrapped(s, x + curve + k - 1, HORIZON - 4 - rise - 1 - (k % 2), timber, 255);
        }
    }
    for (int i = 0; i < 3; i++) {                                            /* a chain sagging from one rib's top to the next's: a catenary in links */
        const int x0 = rib_x[i] + 2;
        const int x1 = rib_x[i + 1] + 2;
        const int y0 = rib_top[i] + 8;
        const int y1 = rib_top[i + 1] + 8;
        for (int x = x0; x <= x1; x++) {
            const float u = (float)(x - x0) / (float)(x1 - x0);
            const int sag = (int)(24.0f * (1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f)));
            const int y = y0 + (int)((float)(y1 - y0) * u) + sag;
            backdrop_put_wrapped(s, x, y, (x / 2) % 2 ? 0x2c4452 : 0x1a2c3a, 255);          /* alternate links */
            backdrop_put_wrapped(s, x, y + 1, (x / 2) % 2 ? 0x1a2c3a : 0x2c4452, 255);
            if (x % 5 == 0) {
                backdrop_put_wrapped(s, x, y - 1, 0xdff2fa, 255);                       /* rime on the links */
            }
        }
    }
    return s;
}

/* ---- Creation ------------------------------------------------------------------------------------------------- */

enum { LAYER_FAR_PEAKS, LAYER_HAZE, LAYER_FAR_WRECKS, LAYER_MASTS, LAYER_MIST, LAYER_RIBS };

_Static_assert(LAYER_RIBS + 1 == WRECK_BACKDROP_LAYERS, "layer list mismatch");

#define FAR_WRECK_PERCENT 18
#define MAST_PERCENT 30
#define RIB_PERCENT 52

bool backdrop_wreck_create(WreckBackdrop *bd, SDL_Renderer *renderer, int view_w)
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
        backdrop_layer_make(&bd->layers[LAYER_HAZE], renderer, backdrop_build_mist(HORIZON - 22, 22, 0xe8d8c0, 80, 0.2f), 12, 2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_FAR_WRECKS], renderer, paint_far_wrecks(), FAR_WRECK_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MASTS], renderer, paint_masts(), MAST_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST], renderer, backdrop_build_mist(HORIZON - 6, 12, 0xcfe6ee, 70, 1.4f), 40, -3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_RIBS], renderer, paint_ribs(), RIB_PERCENT, 0.0f);
    if (!ok) {
        backdrop_wreck_destroy(bd);
    }
    return ok;
}

void backdrop_wreck_destroy(WreckBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    if (bd->aurora != NULL) {
        SDL_DestroyTexture(bd->aurora);
    }
    for (int i = 0; i < WRECK_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_wreck_draw(SDL_Renderer *renderer, const WreckBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    (void)lighting;                                     /* its light is painted into the sky (soft_glow.h) */
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    backdrop_aurora_draw(renderer, bd->aurora, bd->view_w, 8, 12, 30, time);                    /* a mild shimmer high in the dawn sky */
    for (int i = 0; i < WRECK_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
    }
}
