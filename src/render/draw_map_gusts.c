#include "render/draw_map_gusts.h"

#include <math.h>

#include "core/config.h"
#include "render/menu_style.h"
#include "render/paint.h"

enum {
    STREAKS = 26                /* in one gust */
};

#define EVERY   9.0f            /* seconds between gusts */
#define LASTS   3.2f            /* how long one takes to cross */

void draw_map_gusts(SDL_Renderer *renderer, int view_w, float time)
{
    const int round = (int)floorf(time / EVERY);
    const float into = time - (float)round * EVERY - 2.0f;           /* a gust sets off 2 s into each round */
    const float u = fminf(fmaxf(into / LASTS, 0.0f), 1.0f);
    const float envelope = sinf(3.1415927f * u);                      /* 0 at both ends, 1 in the middle */
    const int band_y = 30 + (int)(hash2(round, 3, 0x6057u) % 120u);   /* where this one blows, from the top */
    for (int i = 0; i < STREAKS; i++) {
        const uint32_t h = hash2(i, round, 0x6a57u);
        const int len = 8 + (int)(h % 14u);
        const int y = band_y + (int)((h >> 5) % 64u) - 32;
        const float lag = (float)((h >> 11) % 100u) / 100.0f * 0.35f;   /* the streaks trail one another */
        const float p = fminf(fmaxf(u - lag, 0.0f), 1.0f);
        const int x = (int)lroundf(-30.0f + p * (float)(view_w + 60));
        const int alpha = (int)(170.0f * envelope * (1.0f - lag));
        menu_fill(renderer, x, y, len, 1, 0xf4f9ff, alpha);
        menu_fill(renderer, x + len / 3, y + 1, len / 2, 1, 0xcfe3ff, alpha / 2);
    }
}
