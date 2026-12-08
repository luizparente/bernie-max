/*
 * room_kitchen_dishwasher.c - The dishwasher: a stainless steel door brushed in long vertical lines, a black
 *   control panel across the top with its row of buttons and a small light, a long bar handle under it, a
 *   dark sticker, and the toe kick.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define TOE_H 3
#define PANEL_H 7

void room_kitchen_dishwasher_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int body_h = pen->h - TOE_H;
    for (int x = 0; x < w; x++) {                                        /* brushed steel: each column its own shade */
        const uint32_t n = hash2(x, 0, 0xd15u) % 4u;
        pen_col(pen, x, 0, body_h - 1, n == 0 ? KSS_HI : (n == 3 ? KSS_LO : KSS));
    }
    pen_col(pen, 0, 0, body_h - 1, KSS_DK);
    pen_col(pen, w - 1, 0, body_h - 1, KSS_HI);
    pen_run(pen, 0, w - 1, body_h - 1, KSS_DK);
    pen_box(pen, 0, 0, w, PANEL_H, BLACK);                               /* the black control panel */
    pen_run(pen, 0, w - 1, 0, BLACK_HI);
    pen_run(pen, 0, w - 1, PANEL_H - 1, BLACK_DK);
    for (int i = 0; i < 5; i++) {                                        /* its buttons, and the light */
        pen_box(pen, 8 + i * 5, 3, 3, 2, BLACK_HI);
    }
    pen_box(pen, w - 9, 3, 2, 2, 0x4de3c8);
    kitchen_bar_h(pen, 6, PANEL_H + 2, w - 12);                          /* the handle */
    pen_run(pen, 6, w - 7, PANEL_H + 4, KSS_DK);
    pen_box(pen, w - 14, 17, 6, 4, BLACK_LO);                            /* the sticker */
    pen_dot(pen, w - 13, 18, KSS_HI);
    pen_box(pen, 0, body_h, w, TOE_H, KC_TOE);
    pen_run(pen, 0, w - 1, body_h, KC_DK);
    for (int x = 0; x < w; x++) {                                        /* the counter's shadow */
        if (bayer4(pen->wx + x, pen->wy + PANEL_H + 7) < 4) {
            pen_dot(pen, x, PANEL_H + 7, KSS_LO);
        }
    }
}
