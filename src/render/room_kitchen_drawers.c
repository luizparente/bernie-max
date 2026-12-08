/*
 * room_kitchen_drawers.c - The stack of four drawers (the top one a shallower cutlery drawer, the two at the foot deepest), white fronts with a
 *   groove between them and a black bar pull across each, on the dark toe kick.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define TOE_H 3
#define BAR_LEN 14

void room_kitchen_drawers_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const int k_edge[5] = { 0, 6, 13, 21, 29 };               /* where each drawer starts: shallow, then three deep */
    const int w = pen->w;
    for (int i = 0; i < 4; i++) {
        const int y0 = k_edge[i];
        const int y1 = k_edge[i + 1];
        pen_box(pen, 0, y0, w, y1 - y0, KC);
        pen_run(pen, 0, w - 1, y0, KC_HI);
        pen_run(pen, 0, w - 1, y1 - 1, KC_DK);
        pen_col(pen, 0, y0, y1 - 1, KC_DK);
        pen_col(pen, w - 1, y0, y1 - 1, KC_HI);
        pen_run(pen, 3, w - 4, y0 + 2, KC_LO);                           /* the groove of the drawer's panel */
        kitchen_bar_h(pen, (w - BAR_LEN) / 2, y0 + (y1 - y0) / 2, BAR_LEN);
    }
    pen_box(pen, 0, k_edge[4], w, pen->h - k_edge[4], KC_TOE);
    pen_run(pen, 0, w - 1, k_edge[4], KC_DK);
    for (int x = 0; x < w; x++) {                                        /* the counter's shadow */
        if (bayer4(pen->wx + x, pen->wy) < 11) {
            pen_dot(pen, x, 0, KC_DK);
        }
    }
}
