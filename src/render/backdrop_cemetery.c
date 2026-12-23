/*
 * backdrop_cemetery.[ch] - See backdrop_cemetery.h.
 */
#include "render/backdrop_cemetery.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_layer.h"
#include "render/draw_moon.h"
#include "render/draw_night_cloud.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define HORIZON (SCREEN_H - 32)
#define MOON_Y 54
#define MOON_RADIUS 30

/* A line of far hills with headstones and bare trees standing on it. */
static void ridge(SDL_Renderer *renderer, int off, int view_w, int base, float swell, uint32_t rgb, uint32_t lit, uint32_t salt)
{
    for (int x = 0; x < view_w; x++) {
        const float at = (float)(x + off);
        const int top = base + (int)lroundf(sinf(at * 0.017f + (float)salt) * swell + sinf(at * 0.043f) * swell * 0.4f);
        for (int y = top; y < HORIZON; y++) {
            fill_square(renderer, y == top ? lit : rgb, x, y, 1);
        }
    }
    for (int k = off / 19 - 1; k * 19 - off < view_w + 19; k++) {
        const uint32_t h = hash2(k, (int)salt, 0x13u);
        const int x = k * 19 - off + (int)(h % 9u);
        const float at = (float)(x + off);
        const int foot = base + (int)lroundf(sinf(at * 0.017f + (float)salt) * swell + sinf(at * 0.043f) * swell * 0.4f) + 1;
        if (h % 5u < 2u) {                                  /* a cross */
            for (int i = 0; i < 9; i++) {
                fill_row(renderer, x, foot - i, 2, rgb);
            }
            fill_row(renderer, x - 2, foot - 6, 6, rgb);
        } else if (h % 5u < 4u) {                           /* a stone */
            for (int i = 0; i < 6; i++) {
                fill_row(renderer, x - 2 + (i == 5), foot - i, i == 5 ? 3 : 5, rgb);
            }
        } else if (h % 11u < 6u) {                          /* a bare tree: a leaning trunk and crooked boughs, no two alike */
            const int tall = 18 + (int)(h % 9u), lean = (h / 9u) % 2u == 0u ? 1 : -1;
            for (int i = 0; i < tall; i++) {
                fill_row(renderer, x + lean * (i / 9), foot - i, i < tall / 2 ? 3 : 2, rgb);
            }
            for (int b = 0; b < 4; b++) {
                const uint32_t v = hash2(k, b, salt + 31u);
                const int side = (b + (int)(h % 2u)) % 2 == 0 ? 1 : -1, from = tall / 3 + b * tall / 6, long_ = 4 + (int)(v % 8u);
                int bx = x + lean * (from / 9) + 1, by = foot - from;
                for (int step = 0; step < long_; step++) {
                    bx += side;
                    by -= (int)((v >> (step % 16)) & 1u);
                    fill_square(renderer, rgb, bx, by, step < long_ / 2 ? 2 : 1);
                }
                fill_square(renderer, rgb, bx, by - 3, 1);
                fill_square(renderer, rgb, bx, by - 2, 1);
                fill_square(renderer, rgb, bx, by - 1, 1);
            }
        }
    }
}

void draw_cemetery_backdrop(SDL_Renderer *renderer, int camera, int view_w, float time)
{
    static const uint32_t k_sky[7] = { 0x0c0a20, 0x121030, 0x191842, 0x222454, 0x2c3266, 0x394478, 0x4a5a8a };
    draw_layer_begin(view_w);
    for (int y = 0; y < HORIZON; y++) {
        const float v = (float)y / (float)HORIZON * 6.0f;
        for (int x = 0; x < view_w; x++) {
            fill_square(renderer, k_sky[mini(dither_level(v, x, y), 6)], x, y, 1);
        }
    }
    for (int i = 0; i < 50; i++) {
        const uint32_t h = hash2(i, 0, 0x99u);
        if ((h >> 3) % 5u != (uint32_t)(time * 2.0f) % 5u) {
            fill_square(renderer, 0xaab8e0, (int)(h % (uint32_t)view_w), (int)((h >> 9) % 90u), 1);
        }
    }
    const int moon_x = view_w - 92;                             /* (it is too far off to move at all as he walks) */
    draw_moon(renderer, moon_x, MOON_Y, MOON_RADIUS, &k_moon_cold);
    draw_night_cloud(renderer, moon_x + (int)lroundf(sinf(time * 0.11f) * 30.0f), MOON_Y + 17, 92, 0x51u, moon_x, MOON_Y);       /* a rag of cloud across its face */
    for (int i = 0; i < 4; i++) {
        static const int k_base[4] = { 34, 92, 118, 70 }, k_wide[4] = { 170, 140, 210, 110 };
        const int span = view_w + 260;
        const int x = ((i * 157 + 30 + (int)(time * (3.0f + (float)(i % 3))) - camera / 10) % span + span) % span - 130;
        draw_night_cloud(renderer, x, k_base[i], k_wide[i], 0x2du + (uint32_t)i * 7u, moon_x, MOON_Y);
    }
    ridge(renderer, camera / 6, view_w, 138, 9.0f, 0x222a54, 0x56689c, 1u);
    ridge(renderer, camera / 3, view_w, 162, 7.0f, 0x161a38, 0x3c4a78, 4u);
    draw_layer_end(renderer);
    SDL_SetRenderDrawColor(renderer, 0x09, 0x08, 0x14, 255);       /* under the ground line: an open grave is a drop into black */
    const SDL_Rect under = { 0, HORIZON + 2, view_w, SCREEN_H - HORIZON - 2 };
    SDL_RenderFillRect(renderer, &under);
}

void draw_grave_fog(SDL_Renderer *renderer, int camera, int view_w, float time, float thick)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int band = 0; band < 3; band++) {
        const float speed = 7.0f + 5.0f * (float)band, base = (float)(HORIZON - 34 + band * 15);
        for (int x = 0; x < view_w; x++) {
            const float at = (float)(x + camera * (band + 2) / 4) + time * speed * (band == 1 ? -1.0f : 1.0f);
            const float swell = sinf(at * 0.031f + (float)band * 2.0f) * 7.0f + sinf(at * 0.079f) * 3.0f;
            const int top = (int)lroundf(base + swell);
            for (int y = top; y < top + 22 && y < SCREEN_H; y++) {
                const float into = (float)(y - top);
                const float density = minf(into / 7.0f, 1.0f) * minf((22.0f - into) / 9.0f, 1.0f);
                if (dither_level(density, x, y) > 0) {
                    SDL_SetRenderDrawColor(renderer, 150, 166, 210, (Uint8)(60.0f * thick));
                    SDL_RenderDrawPoint(renderer, x, y);
                }
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
