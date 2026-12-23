/*
 * draw_night_village.c - See draw_night_village.h.
 */
#include "render/draw_night_village.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_night_cottage.h"
#include "render/draw_night_pine.h"
#include "render/draw_night_snowman.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define FAR_HAZE 190
#define MID_HAZE 100
#define NEAR_CELL 72        /* one plot of the near street */
#define MID_CELL 40

/* The height of a layer's snowy ground at world column `wx`. */
static int ground(int wx, int base, float swell, float wave, float phase)
{
    return base + (int)lroundf(sinf((float)wx * wave + phase) * swell + sinf((float)wx * wave * 2.7f) * swell * 0.35f);
}

static void snowfield(SDL_Renderer *renderer, int view_w, int off, int base, float swell, float wave, float phase, int haze)
{
    for (int x = 0; x < view_w; x++) {
        const int top = ground(x + off, base, swell, wave, phase);
        for (int y = top; y < SCREEN_H; y++) {
            const float deep = (float)(y - top) / 16.0f;
            const uint32_t colour = y == top ? 0xf4f8ffu : (y == top + 1 ? 0xd4e0fau : (dither_level(clampf(deep, 0.0f, 1.0f), x, y) > 0 ? 0x7888c4u : 0xa8b8e8u));
            fill_square(renderer, night_haze(colour, haze), x, y, 1);
        }
    }
}

/* A fir in tiers, a few px tall, for the far hills (the nearer ones are the forest's own trees: draw_night_pine.h). */
static void far_pine(SDL_Renderer *renderer, int mid, int base, int tall, int haze)
{
    const uint32_t ink = night_haze(0x0c1028u, haze), green = night_haze(0x1c5a48u, haze), dark = night_haze(0x10382eu, haze), snow = night_haze(0xe4eeffu, haze);
    for (int row = 0; row < tall; row++) {
        const int y = base - 3 - tall + row + 1, tier = row % (tall / 3 + 1);
        const int half = 1 + tier * 2 / 3 + row / 4;
        fill_row(renderer, mid - half - 1, y, 2 * half + 3, ink);
        fill_row(renderer, mid - half, y, half + 1, green);
        fill_row(renderer, mid + 1, y, half, dark);
        if (tier == tall / 3 || row == 0) {
            fill_row(renderer, mid - half, y, half / 2 + 2, snow);
            fill_row(renderer, mid + half / 2, y, half / 2 + 1, snow);
        }
    }
    for (int i = 0; i < 3; i++) {
        fill_row(renderer, mid - 1, base - i, 3, night_haze(0x4a2c1cu, haze));
    }
}

static void lamp(SDL_Renderer *renderer, int x, int base)
{
    for (int i = 0; i < 22; i++) {
        fill_row(renderer, x - 1, base - i, 2, i % 9 == 0 ? 0x3c3c60u : 0x14122au);
    }
    fill_row(renderer, x - 3, base, 7, 0x14122au);
    for (int i = 0; i < 6; i++) {
        fill_row(renderer, x - 3, base - 27 + i, 7, 0x14122au);
        if (i > 0 && i < 5) {
            fill_row(renderer, x - 2, base - 27 + i, 5, i < 3 ? 0xfff4bcu : 0xffc858u);
        }
    }
    fill_row(renderer, x - 4, base - 28, 9, 0xf4f8ffu);
    fill_row(renderer, x - 2, base - 29, 5, 0xf4f8ffu);
    soft_glow_draw(renderer, (SDL_Rect){ x - 3, base - 27, 7, 6 }, 16, 0xf8c468u, 120.0f);
}

static void far_hills(SDL_Renderer *renderer, int view_w, int off, float time)
{
    snowfield(renderer, view_w, off, 178, 7.0f, 0.019f, 1.0f, FAR_HAZE);
    for (int k = off / 23 - 1; k * 23 - off < view_w + 23; k++) {
        const uint32_t h = hash2(k, 11, 0x21u);
        const int x = k * 23 - off + (int)(h % 11u), foot = ground(x + off, 178, 7.0f, 0.019f, 1.0f) + 1;
        if (h % 3u == 0u) {
            far_pine(renderer, x, foot, 9 + (int)((h >> 4) % 5u), FAR_HAZE - 30);
        } else {
            const Cottage c = { 11 + (int)((h >> 4) % 5u) + 1, 6, 5, h, FAR_HAZE - 40 };
            draw_night_cottage(renderer, x, foot, &c, time);
        }
    }
}

static void mid_street(SDL_Renderer *renderer, int view_w, int off, float time)
{
    snowfield(renderer, view_w, off, 196, 4.0f, 0.023f, 3.0f, MID_HAZE);
    for (int k = off / MID_CELL - 2; k * MID_CELL - off < view_w + MID_CELL; k++) {
        const uint32_t h = hash2(k, 12, 0x22u);
        const int x = k * MID_CELL - off, foot = ground(x + off + 12, 196, 4.0f, 0.023f, 3.0f) + 2;
        if (h % 4u == 0u) {
            draw_night_pine(renderer, x + 8, foot, (int)((h >> 4) % 2u), (int)((h >> 6) % 3u), MID_HAZE, false, time);
            draw_night_pine(renderer, x + 28, foot + 2, 0, (int)((h >> 9) % 3u), MID_HAZE, false, time);
        } else {
            const Cottage c = { 24 + (int)((h >> 4) % 9u), 12 + (int)((h >> 8) % 4u), 10 + (int)((h >> 12) % 5u), h >> 2, MID_HAZE };
            draw_night_cottage(renderer, x + 4, foot, &c, time);
        }
    }
}

/* One plot of the near street: a cottage, or now and then the church, or a little square with a lit tree. */
static void plot(SDL_Renderer *renderer, int k, int x, int off, float time)
{
    const uint32_t h = hash2(k, 13, 0x23u);
    const int foot = ground(x + off + 30, 219, 2.0f, 0.02f, 0.0f);
    const int kind = ((k % 7) + 7) % 7;
    if (kind == 3) {
        draw_night_church(renderer, x + 6, foot, 0, time);
    } else if (kind == 5) {
        draw_night_pine(renderer, x + 30, foot, 3, (int)(h % 3u), 0, true, time);
        draw_night_snowman(renderer, x + 61, foot - 1, -1, time);
        lamp(renderer, x + 8, foot + 1);
    } else {
        const Cottage c = { 38 + (int)((h >> 4) % 15u), 22 + (int)((h >> 9) % 6u), 17 + (int)((h >> 13) % 8u), h >> 1, 0 };
        draw_night_cottage(renderer, x + 6, foot, &c, time);
        if ((h >> 17) % 3u == 0u) {
            lamp(renderer, x + NEAR_CELL - 3, foot + 1);
        } else if ((h >> 17) % 3u == 1u) {
            draw_night_pine(renderer, x + NEAR_CELL - 2, foot + 1, 0, (int)((h >> 20) % 3u), 0, true, time);
        }
    }
}

void draw_night_village(SDL_Renderer *renderer, int view_w, int scroll, float time)
{
    far_hills(renderer, view_w, scroll / 8, time);
    mid_street(renderer, view_w, scroll / 4, time);
    const int off = scroll / 2;
    snowfield(renderer, view_w, off, 219, 2.0f, 0.02f, 0.0f, 0);
    for (int k = off / NEAR_CELL - 2; k * NEAR_CELL - off < view_w + NEAR_CELL; k++) {
        plot(renderer, k, k * NEAR_CELL - off, off, time);
    }
}
