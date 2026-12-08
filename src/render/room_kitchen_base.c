/*
 * room_kitchen_base.c - Base cabinets under the counter: raised-panel white doors (about 40 pixels wide each), a black
 *   bar handle standing at the top of each where two doors meet, the shadow the counter throws under its edge,
 *   and the dark recessed toe kick at the foot.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define DOOR_W 40
#define TOE_H 3
#define BAR_LEN 8

void room_kitchen_base_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int door_h = pen->h - TOE_H;
    const int doors = (w + DOOR_W / 2) / DOOR_W;
    for (int i = 0; i < doors; i++) {
        const int x0 = w * i / doors;
        const int x1 = w * (i + 1) / doors;
        kitchen_door_face(pen, x0, 0, x1 - x0, door_h, false);
        kitchen_bar_v(pen, i % 2 == 0 ? x1 - 6 : x0 + 4, 3, BAR_LEN);
    }
    pen_box(pen, 0, door_h, w, TOE_H, KC_TOE);                           /* the toe kick, recessed and dark */
    pen_run(pen, 0, w - 1, door_h, KC_DK);
    for (int x = 0; x < w; x++) {                                        /* the counter's shadow */
        if (bayer4(pen->wx + x, pen->wy) < 11) {
            pen_dot(pen, x, 0, KC_DK);
        }
        if (bayer4(pen->wx + x, pen->wy + 1) < 6) {
            pen_dot(pen, x, 1, KC_LO);
        }
    }
}
