#include "render/draw_map_waves.h"

#include <math.h>

#include "render/menu_style.h"

#define CREST_EVERY 3           /* one sparkle in this many is a wave crest instead */

#define CREST_LIGHT 0xbfe0f8u
#define CREST_SHADOW 0x2a5f9eu

void draw_map_waves(SDL_Renderer *renderer, const MapSparkle sparkles[MAP_SEA_SPARKLES], float time)
{
    for (int i = 0; i < MAP_SEA_SPARKLES; i++) {
        const MapSparkle *s = &sparkles[i];
        if (i % CREST_EVERY == 0) {
            /* A crest rolls slowly across and back, swelling as it comes up and fading as it falls. */
            const float swing = sinf(time * 0.45f + s->phase * 6.2831853f);
            const int x = s->x + (int)lroundf(swing * 4.0f);
            const int length = 3 + (int)(s->phase * 4.0f);
            const int alpha = 70 + (int)(110.0f * (0.5f + 0.5f * swing));
            menu_fill(renderer, x, s->y + 1, length, 1, CREST_SHADOW, alpha / 2);
            menu_fill(renderer, x, s->y, length, 1, CREST_LIGHT, alpha);
            menu_fill(renderer, x + 1, s->y - 1, length - 2, 1, CREST_LIGHT, alpha / 2);
            continue;
        }
        const float t = fmodf(time * 0.55f + s->phase, 1.0f);
        if (t > 0.2f) {
            continue;
        }
        menu_fill(renderer, s->x, s->y, 1, 1, 0xffffff, 255);
        if (t < 0.1f) {
            menu_fill(renderer, s->x - 1, s->y, 3, 1, 0xdcefff, 200);
            menu_fill(renderer, s->x, s->y - 1, 1, 3, 0xdcefff, 200);
        }
    }
}
