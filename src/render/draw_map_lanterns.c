#include "render/draw_map_lanterns.h"

#include <math.h>

#include "core/config.h"
#include "render/menu_style.h"
#include "render/paint.h"
#include "render/soft_glow.h"

enum {
    LANTERNS = 14
};

#define RISE_SECONDS 26.0f      /* one lantern's climb, from the water to out of sight */

void draw_map_lanterns(SDL_Renderer *renderer, int view_w, int island_x, int island_w, float time)
{
    const int sea = view_w - island_w;                  /* the width of sea there is, both sides together */
    const int left_sea = island_x;
    for (int i = 0; i < LANTERNS; i++) {
        const uint32_t h = hash2(i, 5, 0x1a47u);
        const float phase = (float)(h % 1000u) / 1000.0f;
        const float u = fmodf(time / RISE_SECONDS + phase, 1.0f);       /* 0 at the water, 1 at the top */
        const int slot = (int)((h >> 10) % (uint32_t)(sea > 1 ? sea : 1));
        const int base_x = slot < left_sea ? slot : slot - left_sea + island_x + island_w;     /* never over the island */
        const int x = base_x + (int)lroundf(4.0f * sinf(time * 0.8f + (float)i * 2.1f));
        const int y = SCREEN_H - 6 - (int)(u * (float)(SCREEN_H - 20));
        const int fade = (int)(255.0f * fminf(fminf(u * 8.0f, (1.0f - u) * 3.0f), 1.0f));
        const int size = u > 0.5f ? 2 : 3;                                          /* it dwindles as it climbs away */
        soft_glow_draw(renderer, (SDL_Rect){ x - size / 2, y - size, size, size + 2 }, 7, 0xff9a3cu, SOFT_GLOW_PEAK * (float)fade / 255.0f);
        menu_fill(renderer, x - size / 2, y - size, size, size + 2, 0xffcf6a, fade); /* the paper */
        menu_fill(renderer, x - size / 2, y - size, size, 1, 0xd8742c, fade);        /* its dark rim */
        menu_fill(renderer, x, y, 1, 2, 0xfff4c8, fade);                             /* the flame inside */
    }
}
