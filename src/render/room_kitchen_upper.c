/*
 * room_kitchen_upper.c - A run of wall cabinets: a crown moulding along the top, tall white doors with arched raised
 *   panels (about 28 pixels wide each, as many as fit), black bar handles standing at the foot of the doors where
 *   two meet, and a shaded underside. Hung high: he walks under them on the counter and never touches them.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define CROWN_H KITCHEN_CROWN_H
#define FOOT_H 2
#define DOOR_W 28               /* about how wide a door is */
#define BAR_LEN 8

void room_kitchen_upper_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    kitchen_crown(pen, w);

    const int doors = (w + DOOR_W / 2) / DOOR_W;
    const int door_h = h - CROWN_H - FOOT_H;
    for (int i = 0; i < doors; i++) {
        const int x0 = w * i / doors;
        const int x1 = w * (i + 1) / doors;
        kitchen_door_face(pen, x0, CROWN_H, x1 - x0, door_h, true);
        const int bar_x = i % 2 == 0 ? x1 - 6 : x0 + 4;                  /* the bars sit where two doors meet */
        kitchen_bar_v(pen, bar_x, CROWN_H + door_h - BAR_LEN - 4, BAR_LEN);
    }
    pen_box(pen, 0, h - FOOT_H, w, FOOT_H, KC_LO);                       /* the cabinets' floor, seen edge-on */
    pen_run(pen, 0, w - 1, h - 1, KC_DK);
}
