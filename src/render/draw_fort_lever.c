/*
 * draw_fort_lever.[ch] - The Snow Fort's lever box (see draw_fort_lever.h).
 */
#include "render/draw_fort_lever.h"

#include <math.h>

#include "core/tuning.h"
#include "render/draw_util.h"

#define OUTLINE   0x141830
#define WOOD      0x6e4a32
#define WOOD_LIT  0x93694a
#define WOOD_DARK 0x432d22
#define IRON      0x5a6478
#define IRON_LIT  0xaab6cc
#define RED       0xc4303c
#define RED_LIT   0xff7a70
#define FROST     0xf4fbff
#define GOLD      0xe8b040

void draw_fort_lever(SDL_Renderer *renderer, int sx, int sy, float thrown, float time)
{
    const int w = FORT_LEVER_W;
    const int body_h = 9;
    const int x0 = sx - w / 2;
    const int y0 = sy - body_h;
    fill_square(renderer, OUTLINE, x0, y0 - 1, 1);                                    /* (the corner pixel keeps the box rounded) */
    for (int py = 0; py < body_h; py++) {
        for (int px = 0; px < w; px++) {
            uint32_t rgb = py < 2 ? WOOD_LIT : (py > body_h - 3 ? WOOD_DARK : WOOD);
            if (px == 0 || px == w - 1 || py == body_h - 1) {
                rgb = OUTLINE;
            } else if (py == 0) {
                rgb = FROST;                                                          /* a cap of snow */
            } else if (px < 3 || px > w - 4) {
                rgb = py % 3 == 1 ? IRON_LIT : IRON;                                  /* iron corner straps */
            }
            fill_square(renderer, rgb, x0 + px, y0 + py, 1);
        }
    }
    fill_square(renderer, OUTLINE, sx - 2, y0 + 3, 1);                                /* the slot the handle comes from */
    fill_square(renderer, OUTLINE, sx - 1, y0 + 3, 1);
    fill_square(renderer, OUTLINE, sx, y0 + 3, 1);
    fill_square(renderer, GOLD, x0 + 1, y0 + body_h - 3, 1);                          /* rivets */
    fill_square(renderer, GOLD, x0 + w - 2, y0 + body_h - 3, 1);
    /* The handle: from the slot, 5 px of iron to a red knob; it swings from upright to over as it is thrown. */
    const float angle = -1.5708f + thrown * 1.2f;                                    /* radians from the right: -90 deg is up */
    const float len = 6.0f;
    const int hx = sx + (int)lroundf(cosf(angle) * len);
    const int hy = y0 + 3 + (int)lroundf(sinf(angle) * len);
    for (int i = 0; i < 6; i++) {
        fill_square(renderer, i < 5 ? IRON_LIT : OUTLINE, sx + (int)lroundf(cosf(angle) * (float)i), y0 + 3 + (int)lroundf(sinf(angle) * (float)i), 1);
    }
    fill_square(renderer, OUTLINE, hx - 2, hy - 2, 4);
    fill_square(renderer, RED, hx - 1, hy - 1, 2);
    if (thrown < 0.5f && fmodf(time, 1.6f) < 0.15f) {
        fill_square(renderer, RED_LIT, hx - 1, hy - 1, 1);                            /* it winks while it waits to be struck */
    }
}
