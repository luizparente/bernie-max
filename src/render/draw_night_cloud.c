/*
 * draw_night_cloud.c - See draw_night_cloud.h.
 */
#include "render/draw_night_cloud.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define SILVER 0xc4d4f8u
#define EDGE 0x5a69a6u
#define LIT 0x434f8au
#define BODY 0x333c72u
#define SHADE 0x2a3163u
#define SILVER_REACH 120        /* a cloud's edge this near the moon is silvered */

static float noise(float x, float y, uint32_t seed)
{
    const int ix = (int)floorf(x), iy = (int)floorf(y);
    const float fx = x - (float)ix, fy = y - (float)iy;
    const float sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
    const float a = (float)(hash2(ix, iy, seed) & 255u), b = (float)(hash2(ix + 1, iy, seed) & 255u);
    const float c = (float)(hash2(ix, iy + 1, seed) & 255u), d = (float)(hash2(ix + 1, iy + 1, seed) & 255u);
    return (a + (b - a) * sx + (c - a) * sy + (a - b - c + d) * sx * sy) / 255.0f;
}

/* How much cloud there is at (x, y) from the middle of the bank (y negative going up), all in its own coordinates so that it drifts without boiling: above 0, cloud; above 1, solid. */
static float thick(float half, float tall, uint32_t seed, float x, float y)
{
    const float u = x / half, v = y / (y < 0.0f ? tall : tall * 0.55f);                 /* humped above, flatter below */
    const float shape = 1.0f - u * u - v * v * 0.9f;
    if (shape <= -0.4f) {
        return -1.0f;
    }
    const float billows = noise(x / 19.0f, y / 8.0f, seed) - 0.5f, rags = noise(x / 8.0f, y / 3.0f, seed + 1u) - 0.5f, fray = noise(x / 3.5f, y / 2.0f, seed + 2u) - 0.5f;
    return (shape + billows * 1.7f + rags * 0.8f + fray * 0.35f - 0.28f) * 2.2f;
}

void draw_night_cloud(SDL_Renderer *renderer, int x, int base, int width, uint32_t seed, int moon_x, int moon_y)
{
    const float half = (float)width / 2.0f, tall = 5.0f + (float)width * 0.055f;
    const int reach = (int)(tall * 1.6f) + 2;
    for (int y = -reach; y <= reach; y++) {
        for (int i = -width / 2; i < width / 2; i++) {
            const float here = thick(half, tall, seed, (float)i, (float)y);
            const int px = x + i, py = base + y;
            if (here <= 0.0f || (here < 1.0f && dither_level(here, px, py) == 0)) {
                continue;
            }
            const int mx = px - moon_x, my = py - moon_y;
            const bool near_moon = mx * mx + my * my < SILVER_REACH * SILVER_REACH;
            const float over = thick(half, tall, seed, (float)i, (float)(y - 3));      /* what lies just above it */
            uint32_t colour = BODY;
            if (over <= 0.25f) {
                colour = near_moon ? (thick(half, tall, seed, (float)i, (float)(y - 1)) <= 0.25f ? SILVER : EDGE) : EDGE;
            } else if (over < 1.0f && dither_level(1.0f - over, px, py) > 0) {
                colour = LIT;
            } else if (dither_level(clampf(0.4f + (float)y / tall, 0.0f, 1.0f), px, py) > 0) {
                colour = SHADE;
            }
            fill_square(renderer, colour, px, py, 1);
        }
    }
}
