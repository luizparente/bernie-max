/*
 * draw_lava_spits.[ch] - The blobs of fire the lakes throw up.
 */
#include "render/draw_lava_spits.h"

#include <math.h>

#include "render/draw_util.h"

void draw_lava_spits(SDL_Renderer *renderer, const SpriteSheet *sheet, const LavaSpitField *spits, int origin_x,
                     float time)
{
    static const uint32_t k_tail[3] = { 0xff9a2e, 0xe0501c, 0x8a2410 };
    for (int i = 0; i < MAX_LAVA_SPITS; i++) {
        const LavaSpit *spit = &spits->items[i];
        if (!spit->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(spit->pos.x + LAVA_SPIT_SIZE / 2.0f);
        const int cy = to_pixel(spit->pos.y + LAVA_SPIT_SIZE / 2.0f);
        const float speed = hypotf(spit->vel.x, spit->vel.y);
        const float ux = spit->vel.x / speed;               /* the way it is going */
        const float uy = spit->vel.y / speed;

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        for (int t = 2; t >= 0; t--) {                      /* the tail, oldest first */
            const float back = 4.0f * (float)(t + 1);
            fill_square(renderer, k_tail[t], cx - to_pixel(ux * back) - (5 - t) / 2,
                        cy - to_pixel(uy * back) - (5 - t) / 2, 5 - t);
        }
        const bool stretched = ((int)(time * 20.0f + (float)i) & 1) != 0;
        fill_square(renderer, 0xff7a1e, cx - 4, cy - 3, 8);
        fill_square(renderer, 0xff7a1e, cx - 3, cy - 4, 6);
        if (stretched) {                                    /* a lick of flame behind it */
            fill_square(renderer, 0xff9a2e, cx - to_pixel(ux * 5.0f) - 1, cy - to_pixel(uy * 5.0f) - 1, 3);
        }
        fill_square(renderer, 0xffc040, cx - 3, cy - 2, 6);
        fill_square(renderer, 0xffe890, cx - 2, cy - 1, 4);
        fill_square(renderer, 0xffffff, cx - 1, cy, 2);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx, cy, 200);
    }
}
