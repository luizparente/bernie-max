/*
 * draw_moon.c - See draw_moon.h.
 */
#include "render/draw_moon.h"

#include <math.h>
#include <stddef.h>

#include "core/mathutil.h"
#include "render/draw_layer.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

const MoonLook k_moon_cold = { { 0xf6fbf2u, 0xdcebe2u, 0xb6cccdu, 0x8aa4b6u }, { 0xa9bfc4u, 0x8199adu }, 0x8fb0c4u };
const MoonLook k_moon_warm = { { 0xfffdf0u, 0xfbf0cau, 0xe9d6a4u, 0xc6ae86u }, { 0xd9c799u, 0xbba67fu }, 0xc9bd9eu };

/* Soft value noise over the disc (0..1), for the ragged shores of the seas. */
static float noise(float x, float y)
{
    const int ix = (int)floorf(x), iy = (int)floorf(y);
    const float fx = x - (float)ix, fy = y - (float)iy;
    const float sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
    const float a = (float)(hash2(ix, iy, 0x6du) & 255u), b = (float)(hash2(ix + 1, iy, 0x6du) & 255u);
    const float c = (float)(hash2(ix, iy + 1, 0x6du) & 255u), d = (float)(hash2(ix + 1, iy + 1, 0x6du) & 255u);
    return (a + (b - a) * sx + (c - a) * sy + (a - b - c + d) * sx * sy) / 255.0f;
}

/* How deep in one of the seas the point (u, v) of the unit disc is: below 0 outside them all. */
static float in_sea(float u, float v)
{
    static const float k_seas[6][4] = { { -0.34f, -0.34f, 0.30f, 0.24f }, { 0.08f, -0.46f, 0.22f, 0.18f }, { 0.34f, -0.14f, 0.24f, 0.30f },
                                        { -0.56f, 0.10f, 0.20f, 0.34f }, { -0.10f, 0.02f, 0.26f, 0.18f }, { 0.56f, 0.22f, 0.14f, 0.16f } };
    const float ragged = (noise(u * 5.5f + 9.0f, v * 5.5f + 9.0f) - 0.5f) * 0.9f + (noise(u * 13.0f, v * 13.0f) - 0.5f) * 0.35f;
    float deep = -1.0f;
    for (int i = 0; i < 6; i++) {
        const float du = (u - k_seas[i][0]) / k_seas[i][2], dv = (v - k_seas[i][1]) / k_seas[i][3];
        deep = maxf(deep, 1.0f - sqrtf(du * du + dv * dv) + ragged);
    }
    return deep;
}

/* The craters' work at (u, v): +1 a lit wall, -1 a shaded one, -0.5 the floor, 0 none. */
static float crater(float u, float v, float pixel)
{
    static const float k_craters[9][3] = { { 0.02f, 0.54f, 0.17f }, { -0.42f, 0.46f, 0.10f }, { 0.46f, 0.50f, 0.12f }, { 0.66f, -0.30f, 0.09f }, { -0.66f, -0.30f, 0.07f },
                                           { 0.30f, 0.22f, 0.07f }, { -0.22f, 0.70f, 0.07f }, { 0.20f, -0.74f, 0.08f }, { -0.30f, 0.24f, 0.055f } };
    for (int i = 0; i < 9; i++) {
        const float du = u - k_craters[i][0], dv = v - k_craters[i][1], r = maxf(k_craters[i][2], 1.6f * pixel);
        const float d = sqrtf(du * du + dv * dv);
        if (d > r + pixel * 1.2f) {
            continue;
        }
        const float toward = (du + dv) / maxf(d, 0.001f);          /* > 0 on the far side from the light */
        if (d > r - pixel * 1.4f) {                                 /* the rim: its far inner wall catches the light, the near one is in shadow */
            return toward > 0.3f ? 1.0f : (toward < -0.3f ? -1.0f : 0.0f);
        }
        return -0.5f;
    }
    return 0.0f;
}

static void glow(SDL_Renderer *renderer, int px, int py, float out, float radius, uint32_t colour)
{
    const int alpha = soft_glow_alpha(1.0f - out / (radius * SOFT_GLOW_SPREAD), SOFT_GLOW_PEAK, px, py);
    if (alpha > 0) {
        draw_layer_add(renderer, px, py, colour, alpha);
    }
}

void draw_moon(SDL_Renderer *renderer, int cx, int cy, int radius, const MoonLook *look)
{
    if (look == NULL || radius < 2) {
        return;
    }
    const int reach = radius + (int)ceilf((float)radius * SOFT_GLOW_SPREAD);
    const float pixel = 1.0f / (float)radius;
    for (int y = -reach; y <= reach; y++) {
        for (int x = -reach; x <= reach; x++) {
            const float d = sqrtf((float)(x * x + y * y)), out = d - (float)radius;
            const int px = cx + x, py = cy + y;
            if (out > 0.4f) {
                glow(renderer, px, py, out, (float)radius, look->glow);
                continue;
            }
            const float u = (float)x * pixel, v = (float)y * pixel;
            const float limb = clampf(u * u + v * v, 0.0f, 1.0f);
            const float shade = limb * limb * 1.7f + (u + v) * 0.34f + 0.32f;          /* bright in the upper left, darkening at the lower right edge */
            int tone = clampi(dither_banded(clampf(shade, 0.0f, 3.0f), px, py, 0.6f), 0, 3);
            const float sea = in_sea(u, v), mark = crater(u, v, pixel);
            uint32_t colour = look->disc[tone];
            if (dither_banded(clampf(sea * 3.0f, 0.0f, 1.0f), px, py, 0.8f) > 0) {
                colour = look->sea[tone > 1 ? 1 : 0];
            }
            /* The great crater in the south throws bright rays across the face. */
            const float ru = u - 0.02f, rv = v - 0.54f, ray_d = sqrtf(ru * ru + rv * rv), angle = atan2f(rv, ru);
            if (ray_d > 0.2f && ray_d < 0.9f && sinf(angle * 9.0f + 0.7f) > 0.93f && dither_level(0.75f * (1.0f - ray_d), px, py) > 0) {
                colour = look->disc[0];
            }
            if (mark > 0.5f) {
                colour = look->disc[0];
            } else if (mark < -0.75f) {
                colour = look->sea[1];
            } else if (mark < -0.25f && tone < 2) {
                colour = look->disc[tone + 1];
            } else if (hash2(x, y, 0x31u) % 41u == 0u && tone < 3) {
                colour = look->disc[tone + 1];                                          /* pocks */
            }
            if (out > -1.0f && u + v < -0.3f) {
                colour = 0xffffffu;                                                     /* the lit edge */
            }
            fill_square(renderer, colour, px, py, 1);
        }
    }
}
