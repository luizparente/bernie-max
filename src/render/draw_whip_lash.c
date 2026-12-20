/*
 * draw_whip_lash.[ch] - The Whip's lash (see draw_whip_lash.h).
 */
#include "render/draw_whip_lash.h"

#include <math.h>

#include "render/draw_util.h"

#define LASH_INK   0x1a0e06
#define LASH_LIT   0xe0a860
#define LASH_MID   0xa86a38
#define LASH_DARK  0x3e2812
#define POPPER     0xff6a54
#define POPPER_HOT 0xffe0a0
#define PI_F       3.14159265f

void draw_whip_lash(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, float amp, float phase, bool popper)
{
    const float dx = (float)(x1 - x0);
    const float dy = (float)(y1 - y0);
    const float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) {
        return;
    }
    const float nx = -dy / len;
    const float ny = dx / len;
    const int steps = (int)(len * 2.0f) + 2;
    enum { MAX_POINTS = 1024 };
    int px[MAX_POINTS];
    int py[MAX_POINTS];
    float pu[MAX_POINTS];
    int count = 0;
    for (int i = 0; i <= steps && count < MAX_POINTS; i++) {
        const float u = (float)i / (float)steps;
        const float wave = amp * sinf(PI_F * u) * sinf(phase + u * len * 0.24f);
        const int x = (int)lroundf((float)x0 + dx * u + nx * wave);
        const int y = (int)lroundf((float)y0 + dy * u + ny * wave);
        if (count > 0 && x == px[count - 1] && y == py[count - 1]) {
            continue;
        }
        px[count] = x;
        py[count] = y;
        pu[count] = u;
        count++;
    }
    const bool steep = fabsf(dy) > fabsf(dx);
    for (int k = 0; k < count; k++) {                                                              /* the ink edge first, all along, so no pixel's ink covers the leather of the one before */
        fill_square(renderer, LASH_INK, px[k] - 1, py[k], 1);
        fill_square(renderer, LASH_INK, px[k] + 1, py[k], 1);
        fill_square(renderer, LASH_INK, px[k], py[k] - 1, 1);
        fill_square(renderer, LASH_INK, px[k], py[k] + 1, 1);
        if (pu[k] < 0.62f) {
            fill_square(renderer, LASH_INK, px[k] + (steep ? 2 : 0), py[k] + (steep ? 0 : 2), 1);
        }
    }
    for (int k = 0; k < count; k++) {
        if (pu[k] < 0.62f) {
            fill_square(renderer, LASH_DARK, px[k] + (steep ? 1 : 0), py[k] + (steep ? 0 : 1), 1);   /* two pixels wide, the shadow side below or right */
        }
        fill_square(renderer, (k / 2) & 1 ? LASH_MID : LASH_LIT, px[k], py[k], 1);                  /* the braid: bands of two tones */
    }
    if (popper) {
        fill_square(renderer, LASH_INK, x1 + (dx >= 0.0f ? 2 : -2), y1, 1);
        fill_square(renderer, POPPER, x1, y1, 1);
        fill_square(renderer, POPPER_HOT, x1 + (dx >= 0.0f ? 1 : -1), y1, 1);
    }
}

void draw_whip_crack(SDL_Renderer *renderer, int x, int y, int size)
{
    for (int k = 1; k <= size; k++) {
        const uint32_t colour = k == size ? 0xffe0a0 : 0xffffff;
        fill_square(renderer, colour, x + k, y, 1);
        fill_square(renderer, colour, x - k, y, 1);
        fill_square(renderer, colour, x, y + k, 1);
        fill_square(renderer, colour, x, y - k, 1);
    }
    fill_square(renderer, 0xffffff, x, y, 1);
    if (size >= 2) {
        fill_square(renderer, 0xffe0a0, x + 1, y - 1, 1);
        fill_square(renderer, 0xffe0a0, x - 1, y + 1, 1);
    }
}
