/*
 * draw_fort_movers.[ch] - The Snow Fort's sliding ice blocks (see draw_fort_movers.h).
 */
#include "render/draw_fort_movers.h"

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_util.h"

#define OUTLINE  0x141830
#define SNOW     0xf4fbff
#define ICE_LIT  0xdff3fc
#define ICE      0xa9d8ee
#define ICE_DEEP 0x6fa8d0
#define ICE_DARK 0x3f6e9a
#define STEEL    0x5a6478
#define STEEL_LIT 0xaab6cc
#define GOLD     0xe8b040

void draw_fort_movers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    (void)time;
    if (!game->fort.present) {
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
        const int rail_l = origin_x + (int)mover->from.x;
        const int rail_r = origin_x + (int)mover->to.x + w;
        if (rail_l > view_w + 4 || rail_r < -4) {
            continue;
        }
        const int rail_y = y + (int)MOVER_THICK + FORT_SLIDER_BODY_PX / 2;       /* the steel rail runs through the block's body, the whole travel */
        for (int rx = rail_l; rx < rail_r; rx++) {
            fill_square(renderer, OUTLINE, rx, rail_y - 1, 1);
            fill_square(renderer, (rx / 4) % 2 == 0 ? STEEL_LIT : STEEL, rx, rail_y, 1);
        }
        for (int e = 0; e < 2; e++) {                                           /* the end stops */
            const int ex = e == 0 ? rail_l : rail_r - 3;            /* (inside the moat: nothing is drawn into the banks) */
            fill_square(renderer, OUTLINE, ex, rail_y - 4, 3);
            fill_square(renderer, GOLD, ex, rail_y - 3, 2);
        }
        const int h = (int)MOVER_THICK + FORT_SLIDER_BODY_PX;
        for (int py = 0; py < h; py++) {
            for (int px = 0; px < w; px++) {
                uint32_t rgb;
                if (py == 0) {
                    rgb = SNOW;
                } else if (py < 3) {
                    rgb = ICE_LIT;
                } else if (py < (int)MOVER_THICK) {
                    rgb = px % 9 == 8 ? ICE_DEEP : ICE;
                } else {
                    rgb = py > h - 4 ? ICE_DARK : (px > w - 8 ? ICE_DEEP : ((px + py) % 11 < 2 ? ICE_LIT : ICE));
                }
                if (px == 0 || px == w - 1 || py == h - 1) {
                    rgb = OUTLINE;
                }
                fill_square(renderer, rgb, x + px, y + py, 1);
            }
        }
        fill_square(renderer, ICE_LIT, x + 6, y + (int)MOVER_THICK + 2, 2);                 /* a crack of light */
        fill_square(renderer, ICE_LIT, x + 8, y + (int)MOVER_THICK + 4, 2);
    }
}
