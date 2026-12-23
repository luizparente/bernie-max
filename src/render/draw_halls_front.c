/*
 * draw_halls_front.[ch] - The nearest things of the halls (see draw_halls_front.h).
 */
#include "render/draw_halls_front.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"

#define INK        0x140f34
#define GOLD_HI    0xfff0a0
#define GOLD       0xc89428
#define PERIOD     208
#define SPEED      130      /* nearer than the room: it goes by faster than the floor */

/* A shallow swag of dark velvet between two gold rosettes, hung from above the screen. */
static void swag(SDL_Renderer *renderer, int x)
{
    for (int dx = 0; dx < 96; dx++) {
        const int low = 3 + (int)lroundf(11.0f * sinf(3.1416f * (float)dx / 95.0f));
        for (int y = 0; y < low; y++) {
            const int fold = (y - (int)lroundf(11.0f * sinf(3.1416f * (float)dx / 95.0f)) + 40) % 5;
            fill_square(renderer, fold == 0 ? 0x5c3884 : (fold < 3 ? 0x342058 : 0x22143c), x + dx, y, 1);
        }
        fill_square(renderer, GOLD, x + dx, low, 1);
        fill_square(renderer, INK, x + dx, low + 1, 1);
        if (dx % 4 == 2) {
            fill_square(renderer, GOLD_HI, x + dx, low + 1, 1);
            fill_square(renderer, GOLD, x + dx, low + 2, 1);
        }
    }
    for (int end = 0; end < 2; end++) {
        const int cx = x + end * 95;
        for (int r = -3; r <= 3; r++) {
            const int half = 3 - (r < 0 ? -r : r) / 2;
            fill_row(renderer, cx - half - 1, 3 + r, 2 * half + 3, INK);
            fill_row(renderer, cx - half, 3 + r, 2 * half + 1, r < 0 ? GOLD_HI : GOLD);
        }
    }
}

/* A strand of crystals swaying on its thread. */
static void strand(SDL_Renderer *renderer, int x, int len, float time, float phase)
{
    int at = x;
    for (int y = 0; y < len; y++) {
        at = x + (int)lroundf(sinf(time * 1.3f + phase) * 3.0f * (float)y / (float)len);
        fill_square(renderer, y % 4 == 0 ? 0xe4f4ff : 0x8890c8, at, y, 1);
        if (y % 9 == 8) {
            fill_square(renderer, 0xa4e0fa, at - 1, y, 1);
            fill_square(renderer, 0xffffff, at + 1, y, 1);
        }
    }
    static const int k_half[9] = { 0, 1, 2, 2, 2, 1, 1, 0, 0 };
    for (int r = 0; r < 9; r++) {
        const int half = k_half[r];
        fill_row(renderer, at - half - 1, len + r, 2 * half + 3, INK);
        for (int dx = -half; dx <= half; dx++) {
            fill_square(renderer, dx > 0 ? 0xe4faff : (dx < 0 ? 0x5c84cc : 0x9cd0f4), at + dx, len + r, 1);
        }
    }
    fill_square(renderer, INK, at, len + 9, 1);
    if ((int)(time * 3.0f + phase) % 7 == 0) {
        for (int i = -3; i <= 3; i++) {
            fill_square(renderer, 0xffffff, at + i, len + 2, 1);
            fill_square(renderer, 0xffffff, at, len + 2 + i, 1);
        }
    }
}

void draw_halls_front(SDL_Renderer *renderer, const SpriteSheet *sheet, int camera_px, int view_w, float time)
{
    (void)sheet;
    const int scroll = camera_px * SPEED / 100;
    for (int left = -(((scroll % PERIOD) + PERIOD) % PERIOD) - PERIOD; left < view_w + PERIOD; left += PERIOD) {
        swag(renderer, left);
        strand(renderer, left + 122, 20, time, 0.0f);
        strand(renderer, left + 132, 9, time, 2.0f);
        strand(renderer, left + 178, 13, time, 4.0f);
    }
    for (int i = 0; i < 22; i++) {                                      /* glints adrift */
        const float x = fmodf((float)(i * 97) + time * (4.0f + (float)(i % 4) * 2.0f) - (float)camera_px * 1.1f + 100000.0f, (float)(view_w + 16)) - 8.0f;
        const float y = 26.0f + fmodf((float)(i * 61) + time * (3.0f + (float)(i % 3) * 1.5f), (float)(SCREEN_H - 60));
        const float beat = sinf(time * 2.6f + (float)i * 1.7f);
        if (beat < 0.3f) {
            continue;
        }
        const int px = (int)x, py = (int)y;
        const uint32_t tip = i % 3 == 0 ? 0xffb0dc : (i % 3 == 1 ? 0xbfe8ff : 0xfff0b0);
        fill_square(renderer, 0xffffff, px, py, 1);
        if (beat > 0.75f) {
            fill_square(renderer, tip, px - 1, py, 1);
            fill_square(renderer, tip, px + 1, py, 1);
            fill_square(renderer, tip, px, py - 1, 1);
            fill_square(renderer, tip, px, py + 1, 1);
        }
    }
}
