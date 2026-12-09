#include "render/draw_map_comet.h"

#include <math.h>

#include "render/menu_style.h"
#include "render/paint.h"

enum {
    TAIL = 12                   /* points in the tail, a pixel and a half apart */
};

#define EVERY       6.5f        /* seconds between two comets */
#define FLIGHT      0.9f        /* seconds one takes to cross */
#define SPAN        96.0f       /* how far it travels, px */

void draw_map_comet(SDL_Renderer *renderer, int view_w, float time)
{
    const int round = (int)floorf(time / EVERY);
    const float into = time - (float)round * EVERY - 1.2f;          /* it sets off 1.2 s into each round */
    const float u = fminf(fmaxf(into / FLIGHT, 0.0f), 1.0f);
    /* It is there from take-off, and its tail burns out in the half second after it lands. */
    const float shown = into > 0.0f ? 1.0f - fminf(fmaxf((into - FLIGHT) / 0.5f, 0.0f), 1.0f) : 0.0f;
    const uint32_t h = hash2(round, 11, 0xc0e7u);
    /* From a place in the top of the screen, falling to one side or the other. */
    const float x0 = 20.0f + (float)(h % (uint32_t)(view_w > 60 ? view_w - 40 : 1));
    const float y0 = 6.0f + (float)((h >> 12) % 70u);
    const float dir = (h & 0x100000u) != 0u ? 1.0f : -1.0f;
    const float vx = dir * SPAN * 0.82f;
    const float vy = SPAN * 0.5f;
    for (int k = TAIL - 1; k >= 0; k--) {
        const float back = fmaxf(u - (float)k * 0.016f, 0.0f);
        const int x = (int)lroundf(x0 + vx * back);
        const int y = (int)lroundf(y0 + vy * back);
        const float fade = 1.0f - (float)k / (float)TAIL;
        const int alpha = (int)(240.0f * fade * fade * shown);
        menu_fill(renderer, x, y, k < 3 ? 2 : 1, k < 3 ? 2 : 1, k == 0 ? 0xffffff : 0xcfe9ff, alpha);
    }
    /* where it goes out: a flash that closes */
    const float out = fminf(fmaxf((into - FLIGHT) / 0.4f, 0.0f), 1.0f);
    const int flash = (int)lroundf(3.0f * sinf(3.1415927f * out));
    const int ex = (int)lroundf(x0 + vx);
    const int ey = (int)lroundf(y0 + vy);
    menu_fill(renderer, ex - flash, ey, 2 * flash + 1, 1, 0xffffff, 220);
    menu_fill(renderer, ex, ey - flash, 1, 2 * flash + 1, 0xffffff, 220);
}
