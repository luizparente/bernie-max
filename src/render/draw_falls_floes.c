/*
 * draw_falls_floes.[ch] - Arctic Falls' drifting ice floes (see draw_falls_floes.h).
 */
#include "render/draw_falls_floes.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define OUTLINE  0x0b2a3a
#define SNOW     0xf4fbff
#define ICE_LIT  0xa8eee8
#define ICE      0x58c8d4
#define ICE_DEEP 0x2a8aa8
#define DROP_PX  7              /* how far the jagged underside hangs below the planks he stands on */

void draw_falls_floes(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &game->workshop.movers.items[i];
        if (!mover->active) {
            continue;
        }
        const int x = origin_x + to_pixel(mover->pos.x);
        const int y = to_pixel(mover->pos.y);
        const int w = (int)mover->width;
        if (x > view_w + 4 || x + w < -4) {
            continue;
        }
        const float rock = sinf(time * 1.3f + mover->pos.x * 0.05f);                     /* it rocks: one pixel up at one end, down at the other */
        for (int px = 0; px < w; px++) {
            const int tilt = (int)lroundf(rock * ((float)px / (float)w - 0.5f) * 2.0f);
            const int jag = ((px * 7 + (int)mover->from.x) % 11) < 4 ? 2 : ((px * 5) % 7 < 3 ? 4 : 0);
            const int h = (int)MOVER_THICK + DROP_PX - jag;
            for (int py = 0; py < h; py++) {
                uint32_t rgb;
                if (py == 0) {
                    rgb = SNOW;
                } else if (py < 3) {
                    rgb = ICE_LIT;
                } else {
                    rgb = py < h - 3 ? ICE : ICE_DEEP;
                    if (((px + py * 3) % 9) == 0) {
                        rgb = ICE_LIT;                                                    /* a glint in the ice */
                    }
                }
                if (px == 0 || px == w - 1 || py == h - 1) {
                    rgb = OUTLINE;
                }
                fill_square(renderer, rgb, x + px, y + py + tilt, 1);
            }
        }
    }
}
