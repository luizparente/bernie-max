/*
 * backdrop_hotsprings.[ch] - The valley of the Hot Springs (see backdrop_hotsprings.h).
 */
#include "render/backdrop_hotsprings.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/hot_puff.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define STRIP_W   BACKDROP_STRIP_W
#define HORIZON   BACKDROP_HORIZON_Y

/* Dusk violet overhead, rose, peach, and gold where the sun sits. */
static const uint32_t k_sky[] = { 0x3c3c74, 0x584a88, 0x805894, 0xac6896, 0xd67c92, 0xf0988a, 0xfab88c, 0xffd49c, 0xffe6b8 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x1c2a44, 0x23405a, 0x2e5c6e, 0x40807e };
static const uint32_t k_sun[4] = { 0xffa478, 0xffc488, 0xffe0a0, 0xfff6d4 };
static const BackdropClouds k_clouds = { 0xffe8d0, 0xf4aca8, 0xb47aa4, 225, 140, 9, 26, 58 };
static const BackdropRange k_far_range = { 30, 96, 46, 24, 46, 74, 0x9a74a4, 0x6a5890, 0xe6a4a0, 0xfff0e4, 0xbc9cc8, 0x5a17u, 80 };
static const BackdropRange k_near_range = { 11, 64, 30, 14, 26, 52, 0x6e5284, 0x463a6c, 0xb07c98, 0xf6dce0, 0x9886b4, 0x17c3u, 190 };

/* The bathhouses along the middle strip: where each stands, how wide, how many roofs, how high its ground is. */
typedef struct House {
    int x, w, floors, ground;
} House;
static const House k_houses[] = { { 96, 72, 2, 170 }, { 372, 52, 1, 162 }, { 610, 88, 2, 176 }, { 900, 56, 1, 166 } };
#define HOUSES ((int)(sizeof k_houses / sizeof k_houses[0]))

#define MID_PARALLAX 22

#define HAZE      0xc4809c
#define ROOF      0x2e3858
#define ROOF_LIT  0x56688c
#define WALL      0x5a2c40
#define WALL_SH   0x3c1e34
#define PILLAR    0xb03c38
#define PILLAR_LIT 0xe06848
#define PAPER     0xffdc94
#define PAPER_SH  0xf0a860
#define SNOW_LIT  0xfff2ee
#define SNOW_SH   0xc4aacc
#define GOLD      0xf6c664
#define JADE_HI   0xd8fce4
#define JADE      0x78ceb4
#define JADE_MID  0x4aa49c
#define JADE_DEEP 0x2e6c78
#define RIM_LIT   0xc89ca8
#define RIM       0x7c5c7c
#define RIM_SH    0x503c60
#define PINE      0x2c3456
#define PINE_LIT  0x4c5474

static void put(SDL_Surface *s, int x, int y, uint32_t rgb)
{
    backdrop_put_wrapped(s, x, y, rgb, 255);
}

/* A plume of far steam: a column of soft, dithered puffs that widens and thins as it climbs, leaning with the wind. */
static void plume(SDL_Surface *s, int x, int foot, int height, uint32_t seed)
{
    for (int i = 0; i < height / 5; i++) {
        const float t = (float)i / (float)(height / 5);
        const int cx = x + (int)lroundf(t * t * 26.0f + sinf((float)i * 1.3f + (float)seed) * 3.0f);
        const int cy = foot - i * 5;
        const float r = 3.0f + t * 9.0f;
        for (int dy = -(int)r; dy <= (int)r; dy++) {
            for (int dx = -(int)r; dx <= (int)r; dx++) {
                const float d = sqrtf((float)(dx * dx + dy * dy)) / r;
                const float cover = (1.0f - t * 0.75f) * (d < 0.5f ? 0.9f : (1.0f - d) * 1.8f);
                if (d <= 1.0f && ((float)bayer4(cx + dx, cy + dy) + 0.5f) / 16.0f < cover) {
                    backdrop_put_wrapped(s, cx + dx, cy + dy, dx - dy > (int)(r * 0.5f) ? 0xfff0e8 : (dx - dy > -(int)(r * 0.5f) ? 0xf0ccd0 : 0xc8a0bc), 150);
                }
            }
        }
    }
}

static SDL_Surface *paint_plumes(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s != NULL) {
        plume(s, 188, 160, 74, 1u);
        plume(s, 505, 168, 56, 3u);
        plume(s, 760, 156, 90, 5u);
        plume(s, 992, 164, 50, 2u);
    }
    return s;
}

/* One upswept roof: a ridge, tiled slopes that flare into lifted eaves, a cap of snow and a gold finial. `eave` is its lowest row, `half` its half width. */
static void roof(SDL_Surface *s, int cx, int eave, int half, int rise)
{
    for (int dx = -half - 6; dx <= half + 6; dx++) {
        const int a = abs(dx);
        const float t = (float)a / (float)(half + 6);
        const int top = eave - rise + (int)lroundf((float)rise * clampf(t * 1.45f, 0.0f, 1.0f)) - (t > 0.82f ? (int)lroundf((t - 0.82f) * 26.0f) : 0);
        const int bottom = eave + 1 - (t > 0.82f ? (int)lroundf((t - 0.82f) * 24.0f) : 0);
        for (int y = top; y <= bottom; y++) {
            uint32_t rgb = (dx + 200) % 4 == 0 ? ROOF : (dx > 0 ? ROOF_LIT : rgb_mix(ROOF, ROOF_LIT, 110));
            if (y - top < 2 + (a % 7 < 3 ? 1 : 0)) {
                rgb = dx > -half / 3 ? SNOW_LIT : SNOW_SH;                  /* snow lying on it */
            }
            if (y == bottom) {
                rgb = dx % 4 == 0 ? GOLD : ROOF;                             /* the tile ends along the eave */
            }
            put(s, cx + dx, y, rgb_mix(rgb, HAZE, 36));
        }
        if (a <= half) {
            put(s, cx + dx, bottom + 1, WALL_SH);                            /* the shadow under the eave */
            put(s, cx + dx, bottom + 2, WALL_SH);
        }
    }
    for (int k = 0; k < 3; k++) {
        put(s, cx - 1 + k, eave - rise - 1, GOLD);
    }
    put(s, cx, eave - rise - 2, GOLD);
    put(s, cx, eave - rise - 3, 0xfff0b0);
}

static void paper_lantern(SDL_Surface *s, int x, int y)
{
    put(s, x, y - 3, WALL_SH);
    put(s, x, y - 2, 0x2a1428);
    for (int dy = -1; dy <= 3; dy++) {
        const int half = dy == -1 || dy == 3 ? 1 : 2;
        for (int dx = -half; dx <= half; dx++) {
            put(s, x + dx, y + dy, dy == -1 || dy == 3 ? 0x6a1c28 : (dx > 0 ? 0xffb050 : (dx == 0 ? 0xf47838 : 0xd04830)));
        }
    }
    put(s, x + 1, y + 1, 0xffe8a0);
    put(s, x, y + 4, GOLD);
}

/* A bathhouse: storeys of red pillars and lit lattice windows, each under its own roof, the upper one narrower. */
static void house(SDL_Surface *s, const House *h)
{
    int ground = h->ground;
    for (int floor = 0; floor < h->floors; floor++) {
        const int half = h->w / 2 - floor * 10;
        const int tall = 17;
        for (int y = ground - tall; y < ground; y++) {
            for (int dx = -half + 3; dx <= half - 3; dx++) {
                put(s, h->x + dx, y, rgb_mix(dx > half / 3 ? WALL : WALL_SH, HAZE, 40));
            }
        }
        for (int px = -half + 6; px <= half - 12; px += 13) {                /* a window between each pair of pillars */
            for (int y = ground - 12; y < ground - 3; y++) {
                for (int dx = 0; dx < 8; dx++) {
                    const bool lattice = dx == 3 || y == ground - 8;
                    put(s, h->x + px + dx + 1, y, lattice ? 0x8a4440 : (y < ground - 8 ? PAPER : PAPER_SH));
                }
            }
        }
        for (int px = -half + 3; px <= half - 3; px += 13) {
            for (int y = ground - tall; y < ground; y++) {
                put(s, h->x + px, y, rgb_mix(PILLAR, HAZE, 30));
                put(s, h->x + px + 1, y, rgb_mix(PILLAR_LIT, HAZE, 30));
            }
        }
        for (int dx = -half; dx <= half; dx++) {                             /* the rail of its veranda */
            put(s, h->x + dx, ground - 3, rgb_mix(PILLAR_LIT, HAZE, 40));
            if (dx % 4 == 0) {
                put(s, h->x + dx, ground - 2, PILLAR);
                put(s, h->x + dx, ground - 1, PILLAR);
            }
            put(s, h->x + dx, ground, RIM_SH);
        }
        roof(s, h->x, ground - tall - 1, half, floor == h->floors - 1 ? 13 : 7);
        paper_lantern(s, h->x - half + 2, ground - tall + 3);
        paper_lantern(s, h->x + half - 2, ground - tall + 3);
        ground -= tall + 9;
    }
}

/* One jade pool held in a rim of pale stone, at row `y`, from `x` for `w`: a skin of light on it, dashes of sky, and what spills over its lip down to `below`. */
static void pool(SDL_Surface *s, int x, int y, int w, int below)
{
    for (int dx = 0; dx < w; dx++) {
        const int round = dx < 3 ? 3 - dx : (dx > w - 4 ? dx - (w - 4) : 0);
        put(s, x + dx, y + round / 2, JADE_HI);
        put(s, x + dx, y + 1 + round / 2, (hash2(x + dx, y, 0x9001u) % 5u == 0) ? 0xffd8c0 : JADE);
        put(s, x + dx, y + 2, (hash2(x + dx / 3, y + 2, 0x9002u) % 3u == 0) ? JADE : JADE_MID);
        put(s, x + dx, y + 3, JADE_DEEP);
        put(s, x + dx, y + 4, RIM_LIT);
        for (int k = 5; k < 9 - round / 2; k++) {
            put(s, x + dx, y + k, (dx + k * 3) % 11 == 0 ? RIM_SH : (k == 8 ? RIM_SH : RIM));
        }
    }
    const int spill = x + w / 3 + (int)(hash2(x, y, 0x9003u) % (uint32_t)(w / 3 + 1));
    for (int yy = y + 4; yy < below; yy++) {                                  /* the thread of water over the lip */
        put(s, spill, yy, JADE_HI);
        put(s, spill - 1, yy, (yy % 3 == 0) ? JADE_HI : JADE);
        put(s, spill + 1, yy, JADE_MID);
    }
    for (int dx = -5; dx <= 5; dx++) {                                        /* ...and the froth where it lands */
        if (bayer4(spill + dx, below) < 12 - abs(dx) * 2) {
            put(s, spill + dx, below - 1, 0xf4fff4);
        }
    }
}

static void dark_pine(SDL_Surface *s, int x, int base, int h)
{
    for (int k = 0; k < h; k++) {
        const int half = (k % 5) + k / 4;
        for (int dx = -half; dx <= half; dx++) {
            uint32_t rgb = dx > half / 3 ? PINE_LIT : PINE;
            if (k % 5 <= 1 && abs(dx) <= half - 1) {
                rgb = dx > 0 ? SNOW_LIT : SNOW_SH;
            }
            put(s, x + dx, base - h + k, rgb_mix(rgb, HAZE, 50));
        }
    }
}

/* The middle strip: a hillside of terraces, jade pools stepping down it, pines, and the bathhouses among them. */
static SDL_Surface *paint_terraces(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < STRIP_W; x++) {                                       /* the hill they are cut into */
        const float u = (float)x / (float)STRIP_W * 6.2831853f;
        const int top = 160 + (int)lroundf(9.0f * sinf(u * 4.0f + 1.0f) + 5.0f * sinf(u * 11.0f));
        for (int y = top; y < SCREEN_H; y++) {
            const int band = (y - top) / 9;
            uint32_t rgb = rgb_mix(0x56406c, HAZE, clampi(90 - band * 34, 0, 256));
            if (y - top < 2) {
                rgb = rgb_mix(x % 3 == 0 ? SNOW_SH : 0xe8c8d8, HAZE, 120);
            } else if (hash2(x / 3, y / 2, 0x4471u) % 13u == 0) {
                rgb = rgb_mix(rgb, 0x2c2448, 90);
            }
            put(s, x, y, rgb);
        }
    }
    for (int i = 0; i < 26; i++) {
        const uint32_t h = hash2(i, 3, 0x7a11u);
        dark_pine(s, i * STRIP_W / 26 + (int)(h % 21u), 166 + (int)((h >> 8) % 8u), 18 + (int)((h >> 16) % 14u));
    }
    for (int i = 0; i < HOUSES; i++) {
        house(s, &k_houses[i]);
    }
    static const struct { int x, y, w, below; } k_pools[] = {
        { 14, 172, 56, 184 },   { 140, 178, 72, 190 },  { 190, 168, 44, 178 },  { 262, 182, 60, 192 },  { 300, 170, 40, 182 },  { 420, 176, 76, 188 },
        { 470, 166, 38, 176 },  { 530, 183, 52, 192 },  { 668, 178, 66, 190 },  { 726, 170, 44, 178 },  { 788, 182, 70, 192 },  { 936, 175, 60, 188 },
        { 986, 167, 40, 175 },  { 352, 185, 56, 192 },  { 860, 172, 36, 182 },
    };
    for (int i = 0; i < (int)(sizeof k_pools / sizeof k_pools[0]); i++) {
        pool(s, k_pools[i].x, k_pools[i].y, k_pools[i].w, k_pools[i].below);
    }
    static const uint32_t k_lit_windows[] = { PAPER, PAPER_SH, 0xffb050, 0xf47838, 0xffe8a0 };
    soft_glow_lit(s, k_lit_windows, 5, 9, 0xffa850, 84.0f);
    return s;
}

/* The near layer: humps of black volcanic rock with a lit right flank and snow on the crowns, snow-laden pines, clumps of bamboo, and cracks that breathe. */
static SDL_Surface *paint_near(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    static const struct { int x, half, h; } k_rocks[] = { { 30, 40, 26 }, { 150, 26, 16 }, { 318, 40, 28 }, { 470, 22, 14 }, { 566, 34, 22 }, { 742, 46, 30 }, { 868, 24, 15 }, { 996, 38, 24 } };
    static const int k_pines[] = { 62, 292, 340, 720, 772, 1020 };
    static const int k_bamboo[] = { 118, 540, 894 };
    for (int i = 0; i < 6; i++) {
        const int x = k_pines[i], h = 46 + (i * 17) % 26;
        for (int k = 0; k < h; k++) {
            const int half = 1 + (k % 9) + k / 5;
            for (int dx = -half; dx <= half; dx++) {
                uint32_t rgb = dx > half / 3 ? 0x2c4060 : 0x1c2844;
                if (k % 9 <= 2 && abs(dx) <= half - (k % 9 == 2 ? 2 : 0)) {
                    rgb = dx > half / 4 ? 0xf0e4f0 : (dx > -half / 2 ? 0xc8bcdc : 0x8c84b4);
                }
                put(s, x + dx, HORIZON - h + k + 4, rgb);
            }
        }
        for (int y = HORIZON; y < SCREEN_H; y++) {
            put(s, x, y, 0x1c1830);
            put(s, x + 1, y, 0x2c2442);
        }
    }
    for (int i = 0; i < 3; i++) {
        for (int c = 0; c < 6; c++) {
            const uint32_t h = hash2(i, c, 0xbab0u);
            const int x = k_bamboo[i] + c * 6 - 14 + (int)(h % 3u);
            const int tall = 30 + (int)((h >> 4) % 34u);
            for (int y = HORIZON - tall; y < SCREEN_H; y++) {
                const bool node = (y + c * 3) % 11 == 0;
                const int lean = (HORIZON - y) * (c - 3) / 90;
                put(s, x + lean, y, node ? 0x8aa070 : 0x34544c);
                put(s, x + 1 + lean, y, node ? 0xc4d490 : 0x5a7c5c);
            }
            for (int leaf = 0; leaf < 5; leaf++) {                            /* narrow leaves off the joints, drooping */
                const int ly = HORIZON - tall + 2 + leaf * 6, side = (leaf + c) % 2 == 0 ? 1 : -1;
                const int lx = x + (HORIZON - ly) * (c - 3) / 90 + (side > 0 ? 2 : -1);
                for (int k = 0; k < 7; k++) {
                    put(s, lx + side * k, ly + k * k / 14, side > 0 ? 0x78a06c : 0x40625a);
                    if (k > 1 && k < 5) {
                        put(s, lx + side * k, ly + k * k / 14 + 1, 0x2c4850);
                    }
                }
            }
        }
    }
    for (int i = 0; i < (int)(sizeof k_rocks / sizeof k_rocks[0]); i++) {
        const int cx = k_rocks[i].x, half = k_rocks[i].half, h = k_rocks[i].h;
        for (int dx = -half; dx <= half; dx++) {
            const float t = (float)dx / (float)half;
            /* three broken peaks, not a dome */
            const float peaks = maxf(maxf(1.0f - fabsf(t + 0.45f) * 1.9f, 1.0f - fabsf(t - 0.05f) * 1.35f), maxf(1.0f - fabsf(t - 0.55f) * 2.1f, (1.0f - fabsf(t)) * 0.45f));
            const int top = HORIZON + 2 - (int)lroundf((float)h * clampf(peaks, 0.05f, 1.0f)) + (int)(hash2((cx + dx) / 3, 0, 0x60c4u) % 3u);
            for (int y = top; y < SCREEN_H; y++) {
                const bool facet = hash2((dx + (y - top) / 2 + 200) / 7, (y - top) / 6, 0x60c5u + (uint32_t)i) % 3u == 0;
                uint32_t rgb = dx > half / 3 ? (facet ? 0x6a5080 : 0x58426e) : (facet ? 0x4c3864 : 0x3c2c54);
                if (y - top < 2 + (dx > 0 ? 1 : 0) && peaks > 0.66f) {
                    rgb = dx > -half / 4 ? 0xf0e4f0 : 0x9c90bc;                /* snow on the crown */
                } else if (y - top < 1) {
                    rgb = dx > 0 ? 0x8a6c8c : 0x4c3c60;
                }
                put(s, cx + dx, y, rgb);
            }
        }
        if (i % 2 == 0) {                                                     /* a crack with a warm mouth, steaming */
            for (int k = 0; k < 9; k++) {
                put(s, cx + 6 + k / 3, HORIZON - h / 2 + k, k < 5 ? 0xe87850 : 0x8a3c40);
                put(s, cx + 7 + k / 3, HORIZON - h / 2 + k, 0x1a1028);
            }
        }
    }
    return s;
}

enum { LAYER_CLOUDS, LAYER_PEAKS, LAYER_PLUMES, LAYER_RIDGE, LAYER_MIST_FAR, LAYER_TERRACES, LAYER_MIST_LOW, LAYER_NEAR };
_Static_assert(LAYER_NEAR + 1 == HOT_BACKDROP_LAYERS, "layer list mismatch");

bool backdrop_hotsprings_create(HotspringsBackdrop *bd, SDL_Renderer *renderer, int view_w)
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
        bd->sun_x = view_w * 200 / MIN_SCREEN_W;
        bd->sun_y = 96;
        backdrop_paint_orb(sky, bd->sun_x, bd->sun_y, k_sun, false);
        soft_glow_orb(sky, bd->sun_x, bd->sun_y, BACKDROP_ORB_RADIUS, 0xffd8a0);
    }
    bd->sky = paint_texture(renderer, sky);
    const bool ok = bd->sky != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_CLOUDS], renderer, backdrop_build_clouds(&k_clouds, 0x407eu), 4, 2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_PEAKS], renderer, backdrop_build_mountains(&k_far_range, BACKDROP_FAR_STRIP_W), 8, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_PLUMES], renderer, paint_plumes(), 11, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_RIDGE], renderer, backdrop_build_mountains(&k_near_range, BACKDROP_NEAR_STRIP_W), 15, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST_FAR], renderer, backdrop_build_mist(HORIZON - 30, 16, 0xf8d0cc, 150, 0.7f), 18, 3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_TERRACES], renderer, paint_terraces(), MID_PARALLAX, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST_LOW], renderer, backdrop_build_mist(HORIZON - 8, 15, 0xf4e0e4, 170, 2.6f), 34, -3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR], renderer, paint_near(), 52, 0.0f);
    if (!ok) {
        backdrop_hotsprings_destroy(bd);
    }
    return ok;
}

void backdrop_hotsprings_destroy(HotspringsBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int i = 0; i < HOT_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

/* The lanterns under the eaves glow and breathe, and vapour lifts off the roofs' chimneys and the pools. */
static void draw_life(SDL_Renderer *renderer, const Lighting *lighting, int camera_px, float time, int view_w)
{
    const int scrolled = camera_px * MID_PARALLAX / 100;
    for (int i = 0; i < HOUSES; i++) {
        const House *h = &k_houses[i];
        int sx = ((h->x - scrolled) % STRIP_W + STRIP_W) % STRIP_W;
        for (int x = sx - STRIP_W; x < view_w + 80; x += STRIP_W) {
            if (x < -80) {
                continue;
            }
            const int flicker = (int)(64.0f + 14.0f * sinf(time * 2.3f + (float)i));
            lighting_glow(renderer, lighting, GLOW_WARM, x - h->w / 2 + 2, h->ground - 13, flicker);
            lighting_glow(renderer, lighting, GLOW_WARM, x + h->w / 2 - 2, h->ground - 13, flicker);
            for (int k = 0; k < 3; k++) {
                const float t = fmodf(time * 0.16f + (float)k * 0.333f + (float)i * 0.27f, 1.0f);
                hot_puff(renderer, x + h->w / 2 + 14 + (int)lroundf(sinf(t * 5.0f + (float)i) * 4.0f), h->ground - 4 - (int)(t * 34.0f), 3.0f + t * 7.0f, 0.8f, 0.8f * (1.0f - t),
                         &k_hot_haze, (uint32_t)(i * 5 + k));
            }
        }
    }
}

void backdrop_hotsprings_draw(SDL_Renderer *renderer, const HotspringsBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    for (int i = 0; i < HOT_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
        if (i == LAYER_TERRACES) {
            draw_life(renderer, lighting, camera_px, time, bd->view_w);
        }
    }
}
