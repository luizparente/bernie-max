/*
 * draw_wind_streaks.[ch] - Streaks of air rushing past (see draw_wind_streaks.h).
 */
#include "render/draw_wind_streaks.h"

#include <math.h>

#include "core/config.h"
#include "core/rng.h"
#include "render/draw_util.h"

#define STREAK_FROM 0.30f           /* they begin to show at this share of full throttle... */
#define STREAK_COLOUR 0xeaf4ff

int wind_streaks_showing(float throttle)
{
    if (throttle <= STREAK_FROM) {
        return 0;
    }
    return 1 + (int)((throttle - STREAK_FROM) / (1.0f - STREAK_FROM) * (float)(WIND_STREAKS - 1) + 0.5f);
}

void draw_wind_streaks(SDL_Renderer *renderer, int view_w, float throttle, float time)
{
    const int showing = wind_streaks_showing(throttle);
    for (int i = 0; i < showing; i++) {
        const uint32_t h = rng_hash(0x5712eaa1u + (uint32_t)i * 7919u);
        const float speed = 320.0f + (float)(h % 240u) + 260.0f * throttle;     /* faster at full throttle */
        const int length = 10 + (int)((h >> 8) % 18u);
        const int y = 14 + (int)((h >> 16) % (uint32_t)(SCREEN_H - 40));
        const float span = (float)(view_w + 2 * length);
        const float travelled = fmodf(time * speed + (float)(h % 1000u), span);
        const int x = view_w + length - (int)travelled;                          /* sliding from the right edge to the left */
        for (int k = 0; k < length; k++) {
            if (((k + i) & 3) != 3) {                                            /* broken a little: a dash of pixels, not a ruled line */
                fill_square(renderer, STREAK_COLOUR, x + k, y, 1);
            }
        }
    }
}
