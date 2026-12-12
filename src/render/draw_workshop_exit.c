/*
 * draw_workshop_exit.[ch] - The way out of the Elf Workshop (see draw_workshop_exit.h).
 */
#include "render/draw_workshop_exit.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define WINDOWS        4            /* along the packing wing */
#define WINDOW_GAP_COLS 9
#define WINDOW_W       26
#define WINDOW_H       30
#define WINDOW_TOP     64

#define OUTLINE   0x1e1008
#define FRAME     0x573520
#define FRAME_LIT 0x9c6a3c
#define LAMP      0xffc258
#define LAMP_HI   0xffe8a0

void draw_workshop_exit_windows(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    static const uint32_t k_cap[WINDOWS] = { 0xd0303a, 0x2c5cc0, 0x8a50d0, 0xe8801c };
    const bool cheer = game->clear_ticks > 0;
    for (int i = 0; i < WINDOWS; i++) {
        const int x = origin_x + (game->workshop.layout.exit_first + 4 + i * WINDOW_GAP_COLS) * TILE_SIZE;
        if (x > view_w + 4 || x + WINDOW_W < -4) {
            continue;
        }
        fill_row(renderer, x - 2, WINDOW_TOP - 2, WINDOW_W + 4, OUTLINE);
        for (int py = 0; py < WINDOW_H; py++) {                                    /* the lit pane in a wooden frame */
            fill_row(renderer, x - 2, WINDOW_TOP + py, WINDOW_W + 4, OUTLINE);
            fill_row(renderer, x - 1, WINDOW_TOP + py, WINDOW_W + 2, py < 2 ? FRAME_LIT : FRAME);
            fill_row(renderer, x + 1, WINDOW_TOP + 2 + py, WINDOW_W - 2, py < WINDOW_H - 4 ? (py < 6 ? LAMP_HI : LAMP) : FRAME);
        }
        for (int py = 2; py < WINDOW_H - 2; py++) {
            fill_square(renderer, FRAME, x + WINDOW_W / 2, WINDOW_TOP + py, 1);            /* the muntin */
        }
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, x + WINDOW_W / 2, WINDOW_TOP + WINDOW_H / 2, 110);
        /* The elf at the glass: a dark little figure with a cap; it hops and waves when he has got out. */
        const int hop = cheer ? (int)lroundf(3.0f * fabsf(sinf(time * 7.0f + (float)i * 1.3f))) : 0;
        const int ex = x + WINDOW_W / 2 + (cheer ? 0 : 4);
        const int ey = WINDOW_TOP + WINDOW_H - 3 - hop;
        fill_row(renderer, ex - 3, ey - 8, 6, 0x3a2a30);                           /* the body */
        fill_row(renderer, ex - 3, ey - 7, 6, 0x2a8a50);
        fill_row(renderer, ex - 2, ey - 12, 4, 0xf0c090);                          /* the face */
        fill_row(renderer, ex - 3, ey - 14, 6, k_cap[i]);                          /* the cap */
        fill_row(renderer, ex - 2, ey - 15, 4, k_cap[i]);
        fill_square(renderer, 0xf0c050, ex + 1, ey - 17, 2);                       /* the bell */
        if (cheer) {
            fill_square(renderer, 0xf0c090, ex - 5, ey - 11 + (int)(time * 9.0f + (float)i) % 3, 2);     /* waving arms */
            fill_square(renderer, 0xf0c090, ex + 4, ey - 12 - (int)(time * 9.0f + (float)i) % 3, 2);
        }
    }
}
