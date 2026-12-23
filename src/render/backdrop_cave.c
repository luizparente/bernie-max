/*
 * backdrop_cave.[ch] - The scenery behind the cave.
 */
#include "render/backdrop_cave.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/paint.h"
#include "render/soft_glow.h"

/* Every strip is this wide, so each repeats seamlessly. */
#define STRIP_W 1056

#define WALL_TOP     0x140d0c
#define WALL_MID     0x261913
#define WALL_BOTTOM  0x3a2118
#define LAVA_HAZE    0x6a2410

/* A smooth ridge height at x: a few slow waves that all repeat after STRIP_W, plus a little per-column jitter. */
static float ridge(int x, float seed)
{
    const float u = (float)x * 6.2831853f / (float)STRIP_W;
    return 0.5f + 0.28f * sinf(u * 3.0f + seed) + 0.16f * sinf(u * 7.0f + seed * 2.3f) +
           0.06f * sinf(u * 19.0f + seed * 5.1f);
}

/* The wall: three bands of dark brown, dithered into each other, and the lava's warm haze rising from the bottom. */
static SDL_Surface *paint_wall(int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int y = 0; y < SCREEN_H; y++) {
        const float v = (float)y / (float)(SCREEN_H - 1);
        for (int x = 0; x < view_w; x++) {
            const int step = dither_level(v * 2.0f, x, y);
            uint32_t rgb = step <= 0 ? WALL_TOP : (step == 1 ? WALL_MID : WALL_BOTTOM);
            /* Rocky grain, in clumps. */
            if ((hash2(x / 3, y / 2, 0x9a11u) & 15u) == 0) {
                rgb = rgb_mix(rgb, 0x4b3a30, 90);
            }
            paint_put(s, x, y, rgb, 255);
        }
    }
    for (int y = SCREEN_H / 2; y < SCREEN_H; y++) {
        const float haze = (float)(y - SCREEN_H / 2) / (float)(SCREEN_H / 2);
        for (int x = 0; x < view_w; x++) {
            const int level = soft_glow_alpha(haze, 130.0f, x, y);
            if (level > 0) {
                uint32_t rgb;
                int alpha;
                (void)paint_get(s, x, y, &rgb, &alpha);
                paint_put(s, x, y, rgb_mix(rgb, LAVA_HAZE, level), 255);
            }
        }
    }
    return s;
}

/* One pixel of a strip, wrapping round at its ends so that it repeats seamlessly. */
static void put_wrapped(SDL_Surface *s, int x, int y, uint32_t rgb)
{
    paint_put(s, ((x % STRIP_W) + STRIP_W) % STRIP_W, y, rgb, 255);
}

/*
 * One spike of rock: a stalactite hanging from the top (`down` is 1) or a stalagmite standing on the bottom
 * (-1), `width` wide at its root and `length` long, tapering to a point. Its left side is lit and its right in shadow.
 */
static void put_spike(SDL_Surface *s, int cx, int down, int width, int length, uint32_t body, uint32_t lit)
{
    for (int d = 0; d < length; d++) {
        const int half = width * (length - d) / (2 * length);
        const int y = down > 0 ? d : SCREEN_H - 1 - d;
        for (int x = cx - half; x <= cx + half; x++) {
            put_wrapped(s, x, y, x - cx <= -half + 1 && half > 1 ? lit : body);
        }
    }
}

/*
 * One strip of formations: the roof's stalactites hanging from the top and stalagmites standing on the floor, a
 * ridge of solid rock under each, and in the far strip a few thin veins of lava glowing in the roof.
 * `reach` is how far they come in (a share of the screen), `body` and `lit` their colours.
 */
static SDL_Surface *paint_formations(float reach, float seed, uint32_t body, uint32_t lit, bool veins)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    /* The ridges the spikes grow from. */
    for (int x = 0; x < STRIP_W; x++) {
        const int roof = (int)(ridge(x, seed) * reach * 34.0f);
        const int floor_rock = (int)(ridge(x + 311, seed + 1.7f) * reach * 26.0f);
        for (int y = 0; y < roof; y++) {
            put_wrapped(s, x, y, body);
        }
        for (int y = 0; y < floor_rock; y++) {
            put_wrapped(s, x, SCREEN_H - 1 - y, body);
        }
    }
    /* The spikes, in two rows along the strip: gaps and sizes from hashes, length from the ridge. */
    for (int side = 0; side < 2; side++) {
        int x = (int)(hash2(side, (int)seed, 0x5b17u) % 9u);
        for (int i = 0; x < STRIP_W; i++) {
            const uint32_t h = hash2(i, side, (uint32_t)(seed * 100.0f));
            const int width = 7 + (int)(h % 14u);
            const float scale = 0.35f + ridge(x, seed + (float)side * 3.1f);
            const int length = (int)((16.0f + (float)((h >> 8) % 60u)) * reach * scale) + 6;
            put_spike(s, x, side == 0 ? 1 : -1, width, length, body, lit);
            x += width / 2 + 4 + (int)((h >> 16) % 18u);
        }
    }
    if (veins) {
        for (int x = 0; x < STRIP_W; x++) {
            if ((hash2(x / 9, 5, 0x7e1au) % 14u) == 0 && x % 9 < 2) {
                for (int y = 2; y < 22; y++) {              /* a vein glowing in the roof's rock */
                    uint32_t rgb;
                    int alpha;
                    if (paint_get(s, x, y, &rgb, &alpha) && alpha > 0) {
                        put_wrapped(s, x, y, y % 3 == 0 ? 0xff7a28 : 0x9a3414);
                    }
                }
            }
        }
    }
    return s;
}

bool backdrop_cave_create(CaveBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->wall = paint_texture(renderer, paint_wall(view_w));
    const bool ok = bd->wall != NULL &&
        backdrop_layer_make(&bd->layers[0], renderer, paint_formations(0.55f, 0.7f, 0x21160f, 0x33241a, true), 10, 0.0f) &&
        backdrop_layer_make(&bd->layers[1], renderer, paint_formations(0.75f, 2.9f, 0x181010, 0x2c1e16, false), 26, 0.0f) &&
        backdrop_layer_make(&bd->layers[2], renderer, paint_formations(0.95f, 4.1f, 0x0f0a0a, 0x241810, false), 52, 0.0f);
    if (!ok) {
        backdrop_cave_destroy(bd);
    }
    return ok;
}

void backdrop_cave_destroy(CaveBackdrop *bd)
{
    if (bd->wall != NULL) {
        SDL_DestroyTexture(bd->wall);
    }
    for (int i = 0; i < CAVE_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

void backdrop_cave_draw(SDL_Renderer *renderer, const CaveBackdrop *bd, const Lighting *lighting,
                        int camera_px, float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->wall, NULL, &screen);
    for (int i = 0; i < CAVE_BACKDROP_LAYERS; i++) {
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
        if (i == 0) {
            /* The lava's glow on the far wall, breathing slowly, between the far and the near rock. */
            for (int x = 40; x < bd->view_w + 80; x += 110) {
                const int shift = (camera_px * 10 / 100) % 110;
                lighting_glow(renderer, lighting, GLOW_LAVA, x - shift, SCREEN_H + 4,
                              (int)(70.0f + 30.0f * sinf(time * 0.8f + (float)x)));
            }
        }
    }
}
