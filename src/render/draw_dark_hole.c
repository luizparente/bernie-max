/*
 * draw_dark_hole.[ch] - See draw_dark_hole.h.
 */
#include "render/draw_dark_hole.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

void draw_dark_hole(SDL_Renderer *renderer, int x, int y, int w, float time)
{
    const int deep = SCREEN_H - y;
    for (int row = 0; row < deep; row++) {
        for (int col = 0; col < w; col++) {
            const float down = (float)row / (float)deep;
            const float side = minf((float)col, (float)(w - 1 - col)) / 10.0f;
            static const uint32_t k_dark[4] = { 0x2c2450, 0x1a1434, 0x0c0818, 0x030206 };
            const float depth = clampf(down * 2.4f + minf(side, 1.0f) * 1.4f, 0.0f, 3.0f);
            fill_square(renderer, k_dark[mini(dither_level(depth, x + col, y + row), 3)], x + col, y + row, 1);
        }
    }
    /* The broken lip on each side. */
    for (int row = 0; row < deep; row++) {
        const int bite = (int)(hash2(row / 3, 1, 0x47u) % 5u), other = (int)(hash2(row / 3, 2, 0x47u) % 5u);
        const uint32_t rgb = row < 5 ? 0xbcd8f8 : row < 14 ? 0x46509c : 0x2c2c6c;
        const float fade = (float)row / (float)deep;
        fill_row(renderer, x, y + row, bite, rgb_mix(rgb, 0x030206, (int)(fade * 255.0f)));
        fill_row(renderer, x + w - other, y + row, other, rgb_mix(rgb, 0x030206, (int)(fade * 255.0f)));
    }
    for (int i = 0; i < 9; i++) {                            /* chips falling */
        const float u = fmodf(time * 0.7f + (float)i * 0.29f, 1.0f);
        const int cx = x + 5 + (i * 23) % (w - 10);
        fill_square(renderer, u < 0.3f ? 0xe6f2ff : u < 0.6f ? 0x7894d8 : 0x32347a, cx, y - 6 + (int)(u * u * (float)deep), i % 3 == 0 ? 3 : 2);
    }
    for (int i = 0; i < 6; i++) {                            /* green motes rising from far below */
        const float u = fmodf(time * 0.3f + (float)i * 0.17f, 1.0f);
        fill_square(renderer, 0x6cc850, x + 8 + (i * 31) % (w - 16) + (int)lroundf(sinf(u * 9.0f + (float)i) * 3.0f), y + deep - 2 - (int)(u * (float)deep * 0.7f), 1);
    }
}
