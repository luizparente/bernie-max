/*
 * map_land.[ch] - The sea and the island of the world map.
 */
#include "render/map_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/paint.h"
#include "world/worlds.h"

/* The island on the board: a rounded slab with a ragged coast. */
#define ISLAND_LEFT     5
#define ISLAND_RIGHT    251
#define ISLAND_TOP      28
#define ISLAND_BOTTOM   180         /* the snow's south edge; the cliff face hangs under it */
#define ISLAND_RADIUS   22.0f
#define COAST_WOBBLE    5.0f        /* how far noise pushes the coast in or out, px */
#define CLIFF_HEIGHT    7

/* The sea, shallow to deep. */
static const uint32_t k_sea[6] = { 0x5aa6e8, 0x4a92d6, 0x3b7fc3, 0x2f6cae, 0x255b99, 0x1d4a82 };
#define VIGNETTE_INK    0x081634u
#define FOAM_LIGHT      0xf2f9ffu
#define FOAM_BLUE       0xc3e2f7u

/* The snow, lightest first. */
static const uint32_t k_snow[4] = { 0xf1f7ff, 0xdfeafb, 0xcddcf7, 0xb9cdf0 };

/* The cliff face under the south coast, from the lip down. */
static const uint32_t k_cliff[CLIFF_HEIGHT] = { 0xc6d8f6, 0x9db5e4, 0x819ad0, 0x6882bb,
                                                0x536ca5, 0x435a92, 0x374a7d };

/* Smooth-ish noise in 0..1: random values on a coarse grid, blended between. */
static float soft_noise(float x, float y, float cell, uint32_t salt)
{
    const float gx = x / cell;
    const float gy = y / cell;
    const int ix = (int)floorf(gx);
    const int iy = (int)floorf(gy);
    const float fx = gx - (float)ix;
    const float fy = gy - (float)iy;
    const float sx = fx * fx * (3.0f - 2.0f * fx);
    const float sy = fy * fy * (3.0f - 2.0f * fy);
    const float a = (float)(hash2(ix, iy, salt) & 0xffffu) / 65535.0f;
    const float b = (float)(hash2(ix + 1, iy, salt) & 0xffffu) / 65535.0f;
    const float c = (float)(hash2(ix, iy + 1, salt) & 0xffffu) / 65535.0f;
    const float d = (float)(hash2(ix + 1, iy + 1, salt) & 0xffffu) / 65535.0f;
    return (a + (b - a) * sx) * (1.0f - sy) + (c + (d - c) * sx) * sy;
}

/* Distance outside the island's rounded slab (negative inside), with the coast pushed about by noise. */
static float island_distance(float bx, float by)
{
    const float cx = (float)(ISLAND_LEFT + ISLAND_RIGHT) / 2.0f;
    const float cy = (float)(ISLAND_TOP + ISLAND_BOTTOM) / 2.0f;
    const float hx = (float)(ISLAND_RIGHT - ISLAND_LEFT) / 2.0f - ISLAND_RADIUS;
    const float hy = (float)(ISLAND_BOTTOM - ISLAND_TOP) / 2.0f - ISLAND_RADIUS;
    const float qx = fabsf(bx - cx) - hx;
    const float qy = fabsf(by - cy) - hy;
    const float outside = hypotf(fmaxf(qx, 0.0f), fmaxf(qy, 0.0f));
    const float inside = fminf(fmaxf(qx, qy), 0.0f);
    const float wobble = (soft_noise(bx, by, 17.0f, 0x2d1u) - 0.5f) * 2.0f * COAST_WOBBLE +
                         (soft_noise(bx, by, 6.0f, 0x3e7u) - 0.5f) * 3.0f;
    return outside + inside - ISLAND_RADIUS + wobble;
}

/* ---- What the ground looks like where things stand ------------------------------------------ */

typedef enum Ground {
    GROUND_FOREST,
    GROUND_LAKE,
    GROUND_ROCK,
    GROUND_CANDY,
    GROUND_MOUNTAIN,
    GROUND_CHURCHYARD,
    GROUND_KEEP,
    GROUND_SPRING,
    GROUND_FLOE,                /* ice on the sea, round the wreck */
    GROUND_COUNT
} Ground;

typedef struct Patch {
    Ground ground;
    float x;                    /* board centre and radii, px */
    float y;
    float rx;
    float ry;
} Patch;

/* North Pole's layout (worlds.c): what the ground is round each landmark. */
static const Patch k_patches[] = {
    { GROUND_FOREST, 24.0f, 152.0f, 30.0f, 22.0f },
    { GROUND_ROCK, 56.0f, 156.0f, 17.0f, 14.0f },
    { GROUND_LAKE, MAP_LAKE_X, MAP_LAKE_Y, MAP_LAKE_RX, MAP_LAKE_RY },
    { GROUND_CANDY, 127.0f, 160.0f, 26.0f, 14.0f },
    { GROUND_MOUNTAIN, 150.0f, 96.0f, 40.0f, 22.0f },
    { GROUND_CHURCHYARD, 34.0f, 76.0f, 22.0f, 14.0f },
    { GROUND_KEEP, 30.0f, 136.0f, 17.0f, 11.0f },
    { GROUND_SPRING, 127.0f, 50.0f, 18.0f, 8.0f },
    { GROUND_FLOE, 206.0f, 191.0f, 22.0f, 6.0f },
};

/* How deep inside a patch a point is: 0 outside, 1 at its heart. */
static float patch_depth(const Patch *patch, float bx, float by)
{
    const float u = (bx - patch->x) / patch->rx;
    const float v = (by - patch->y) / patch->ry;
    const float d = sqrtf(u * u + v * v);
    return clampf(1.0f - d, 0.0f, 1.0f);
}

/* Mixes `tint` into `base` by a dithered amount: whole steps of a third, so the edge is banded. */
static uint32_t tinted(uint32_t base, uint32_t tint, float depth, int x, int y)
{
    const int level = dither_banded(depth * 4.5f, x, y, 0.45f);
    return level <= 0 ? base : rgb_mix(base, tint, level >= 3 ? 256 : level * 110);
}

/* The ground of a point of snow, before the patches. */
static uint32_t snow_at(float bx, float by, int x, int y)
{
    const float u = (bx - (float)(ISLAND_LEFT + ISLAND_RIGHT) / 2.0f) /
                    ((float)(ISLAND_RIGHT - ISLAND_LEFT) / 2.0f);
    const float v = (by - (float)(ISLAND_TOP + ISLAND_BOTTOM) / 2.0f) /
                    ((float)(ISLAND_BOTTOM - ISLAND_TOP) / 2.0f);
    const float drift = soft_noise(bx, by, 24.0f, 0x51u) * 0.9f +
                        soft_noise(bx, by, 9.0f, 0x77u) * 0.45f;
    const float level = 0.2f + (u * u + v * v) * 0.55f + drift * 0.9f;
    int index = dither_banded(level, x, y, 0.5f);
    index = index < 0 ? 0 : (index >= 4 ? 3 : index);
    uint32_t rgb = k_snow[index];
    const uint32_t h = hash2(x, y, 0x5a17u);
    if ((h & 0xffu) == 0u) {
        rgb = 0xffffff;                                     /* a glint of frost */
    } else if (((h >> 8) & 0x1ffu) == 7u) {
        rgb = 0xa9bde8;                                     /* a fleck of shade */
    }
    return rgb;
}

static uint32_t ground_at(const Patch *patch, uint32_t snow, float bx, float by, int x, int y)
{
    const float depth = patch_depth(patch, bx, by);
    if (depth <= 0.0f) {
        return snow;
    }
    const uint32_t h = hash2(x, y, 0x77u + (uint32_t)patch->ground);
    switch (patch->ground) {
    case GROUND_FOREST:
        return tinted(snow, (h & 7u) == 0u ? 0x6fae86 : 0x8fc7a0, depth, x, y);
    case GROUND_ROCK:
        return tinted(snow, (h & 7u) == 0u ? 0x7e8aab : 0x9aa6c6, depth, x, y);
    case GROUND_CANDY:
        return tinted(snow, (h & 7u) == 0u ? 0xe58fb5 : 0xf2bcd2, depth, x, y);
    case GROUND_MOUNTAIN:
        return tinted(snow, 0xa1aed0, depth * 0.8f, x, y);
    case GROUND_CHURCHYARD:
        return tinted(snow, (h & 7u) == 0u ? 0x6f6ba0 : 0x8e8bbc, depth, x, y);
    case GROUND_KEEP:
        return tinted(snow, (h & 7u) == 0u ? 0x6f6590 : 0x8c81ac, depth, x, y);
    case GROUND_SPRING:
    case GROUND_FLOE:           /* (the floes are painted on the sea, never through here) */
    case GROUND_COUNT:
    default:
        return tinted(snow, 0xd9f2ee, depth, x, y);
    case GROUND_LAKE: {
        /* Frozen water: banded blues with streaks of light across it, and a pale bank round it. */
        if (depth < 0.2f) {
            return tinted(snow, 0xf6fbff, depth * 5.0f, x, y);
        }
        const float streak = soft_noise(bx * 0.5f, by * 2.2f, 4.0f, 0x91u);
        int level = dither_banded(streak * 3.0f + depth, x, y, 0.5f);
        level = level < 0 ? 0 : (level > 3 ? 3 : level);
        static const uint32_t k_ice[4] = { 0x7fbbe6, 0x93caef, 0xaad8f5, 0xc8ebfb };
        uint32_t rgb = k_ice[level];
        if ((h & 0x3ffu) < 5u) {
            rgb = 0xffffff;
        } else if ((hash2(x / 3, y, 0x4eu) & 0x1fu) == 0u && depth > 0.3f) {
            rgb = 0x5b9ad0;                                 /* a crack */
        }
        return rgb;
    }
    }
}

/* ---- The sea ----------------------------------------------------------------------------------- */

static uint32_t sea_at(float distance, int x, int y)
{
    if (distance < 1.2f) {
        return (x + y) % 2 == 0 ? FOAM_LIGHT : FOAM_BLUE;                /* the surf */
    }
    if (distance < 3.0f) {
        return ((x + y) & 1) == 0 ? FOAM_BLUE : k_sea[0];
    }
    const float depth = clampf((distance - 2.0f) / 26.0f, 0.0f, 1.0f);
    int level = dither_banded(depth * 5.0f, x, y, 0.55f);
    level = level < 0 ? 0 : (level > 5 ? 5 : level);
    uint32_t rgb = k_sea[level];
    /* Long, low swells: rows a little lighter, broken up by noise. */
    const float swell = soft_noise((float)x * 0.35f, (float)y * 1.6f, 3.0f, 0x13u);
    if (swell > 0.74f && level < 5) {
        rgb = k_sea[level > 0 ? level - 1 : 0];
    }
    return rgb;
}

/* Ice floes scattered on the open water, mostly to fill the sides of a wide screen. */
static bool floe_at(int x, int y, uint32_t *rgb)
{
    const int cell_w = 44;
    const int cell_h = 30;
    for (int dy = -1; dy <= 0; dy++) {
        for (int dx = -1; dx <= 0; dx++) {
            const int cx = x / cell_w + dx;
            const int cy = y / cell_h + dy;
            const uint32_t h = hash2(cx, cy, 0xf10eu);
            if ((h & 3u) != 0u) {
                continue;
            }
            const int fx = cx * cell_w + 6 + (int)((h >> 4) % (uint32_t)(cell_w - 12));
            const int fy = cy * cell_h + 6 + (int)((h >> 12) % (uint32_t)(cell_h - 12));
            const int rx = 3 + (int)((h >> 20) % 4u);
            const int ry = 1 + (int)((h >> 24) % 2u);
            const float u = (float)(x - fx) / ((float)rx + 0.5f);
            const float v = (float)(y - fy) / ((float)ry + 0.5f);
            if (u * u + v * v <= 1.0f) {
                *rgb = v < 0.0f || (u * u + v * v) < 0.4f ? 0xe4f2ff : 0x9ec6ea;
                return true;
            }
        }
    }
    return false;
}

void map_land_paint(SDL_Surface *surface, int view_w, int offset_x,
                    MapSparkle sparkles[MAP_SEA_SPARKLES], MapSeaSpot spots[MAP_SEA_SPOTS])
{
    const int h = MAP_LAND_H;
    for (int i = 0; i < MAP_SEA_SPOTS; i++) {
        spots[i] = (MapSeaSpot){ -100, -100, 0.0f };        /* none until placed */
    }
    /* First the coast, as a mask: which pixels are snow. */
    bool *land = SDL_calloc((size_t)view_w * (size_t)h, sizeof *land);
    float *distance = SDL_calloc((size_t)view_w * (size_t)h, sizeof *distance);
    if (land == NULL || distance == NULL) {
        SDL_free(land);
        SDL_free(distance);
        return;
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < view_w; x++) {
            const float d = island_distance((float)(x - offset_x) + 0.5f, (float)y + 0.5f);
            distance[y * view_w + x] = d;
            land[y * view_w + x] = d < 0.0f;
        }
    }

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < view_w; x++) {
            const float bx = (float)(x - offset_x) + 0.5f;
            const float by = (float)y + 0.5f;
            const float d = distance[y * view_w + x];
            uint32_t rgb;
            if (land[y * view_w + x]) {
                rgb = snow_at(bx, by, x, y);
                for (size_t i = 0; i < sizeof k_patches / sizeof k_patches[0]; i++) {
                    if (k_patches[i].ground != GROUND_FLOE) {
                        rgb = ground_at(&k_patches[i], rgb, bx, by, x, y);
                    }
                }
                if (d > -1.5f) {
                    rgb = rgb_mix(rgb, 0xffffff, 130);               /* a bright lip on the coast */
                }
            } else {
                /* Below the land's south edge, the cliff face. */
                int cliff = -1;
                for (int k = 1; k <= CLIFF_HEIGHT; k++) {
                    if (y - k >= 0 && land[(y - k) * view_w + x]) {
                        cliff = k - 1;
                        break;
                    }
                }
                if (cliff >= 0) {
                    int step = cliff;
                    if ((hash2(x / 2, 0, 0xc11fu) & 1u) != 0u && step < CLIFF_HEIGHT - 1 && step > 0) {
                        step++;                                       /* vertical streaks of strata */
                    }
                    rgb = k_cliff[step];
                } else {
                    rgb = sea_at(d, x, y);
                    uint32_t floe;
                    if (d > 14.0f && floe_at(x, y, &floe)) {
                        rgb = floe;
                    }
                    for (size_t i = 0; i < sizeof k_patches / sizeof k_patches[0]; i++) {
                        if (k_patches[i].ground == GROUND_FLOE) {
                            const float depth = patch_depth(&k_patches[i], bx, by);
                            if (depth > 0.0f) {
                                const bool top = by < k_patches[i].y;
                                rgb = depth > 0.15f ? (top ? 0xeaf6ff : 0xb4d5f0)
                                                    : (((x + y) & 1) != 0 ? 0xcfe6f8 : rgb);
                            }
                        }
                    }
                }
            }
            /* The corners fall into the dark of the polar night: a vignette, banded and dithered. */
            const float nx = ((float)x + 0.5f) / (float)view_w * 2.0f - 1.0f;
            const float ny = (float)y / (float)h * 2.0f - 1.0f;
            const float fall = clampf((hypotf(nx * 0.85f, ny) - 0.74f) / 0.5f, 0.0f, 1.0f);
            const int shade = clampi(dither_level(fall * fall * 2.6f, x, y), 0, 2);
            rgb = rgb_mix(rgb, VIGNETTE_INK, shade * 36);
            paint_put(surface, x, y, rgb, 255);
        }
    }

    /* Where the sea sparkles: open water only, spread by hashing (the rest sit off the board). */
    for (int i = 0; i < MAP_SEA_SPARKLES; i++) {
        sparkles[i] = (MapSparkle){ -10, -10, 0.0f };
    }
    int n = 0;
    for (uint32_t i = 0; n < MAP_SEA_SPARKLES && i < 4000u; i++) {
        const int x = (int)(hash2((int)i, 1, 0x5eau) % (uint32_t)view_w);
        const int y = (int)(hash2((int)i, 2, 0x5ebu) % (uint32_t)h);
        if (land[y * view_w + x] || distance[y * view_w + x] < 6.0f || y < 22 || y > 190) {
            continue;
        }
        sparkles[n++] = (MapSparkle){ x, y, (float)(hash2((int)i, 3, 0x5ecu) & 1023u) / 1024.0f };
    }

    /* Where the sea has life: open water well clear of the coast, the caption and the title, and 34 px from each other. */
    int placed = 0;
    for (uint32_t i = 0; placed < MAP_SEA_SPOTS && i < 4000u; i++) {
        const int x = (int)(hash2((int)i, 4, 0x5edu) % (uint32_t)view_w);
        const int y = 36 + (int)(hash2((int)i, 5, 0x5eeu) % 140u);
        bool crowded = false;
        for (int k = 0; k < placed; k++) {
            crowded = crowded || (spots[k].x - x) * (spots[k].x - x) + (spots[k].y - y) * (spots[k].y - y) < 34 * 34;
        }
        if (land[y * view_w + x] || distance[y * view_w + x] < 22.0f || crowded) {
            continue;
        }
        spots[placed++] = (MapSeaSpot){ x, y, (float)(hash2((int)i, 6, 0x5efu) & 1023u) / 1024.0f };
    }
    SDL_free(land);
    SDL_free(distance);
}
