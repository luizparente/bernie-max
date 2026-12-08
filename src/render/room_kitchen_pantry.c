/*
 * room_kitchen_pantry.c - The tall cabinet at the end of the run, from the floor to the top of the wall cabinets: its
 *   upper door is exactly a wall cabinet's (the crown, an arched raised panel, a black bar handle at the foot), a groove
 *   under it, and below that one door that reaches the floor, with a raised panel of its own (square, like the base
 *   cabinets') and the dark toe kick. The learning tower stands in front of it; he never touches it.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define UPPER_H 80              /* as tall as the wall cabinets */
#define FOOT_H 2                /* the groove between the two doors: the upper door's underside */
#define TOE_H 3
#define BAR_LEN 8
#define LOWER_BAR_LEN 12        /* the lower door is a tall one: a longer bar */

void room_kitchen_pantry_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    kitchen_crown(pen, w);                                               /* the upper door: a wall cabinet's */
    const int door_h = UPPER_H - KITCHEN_CROWN_H - FOOT_H;
    kitchen_door_face(pen, 0, KITCHEN_CROWN_H, w, door_h, true);
    kitchen_bar_v(pen, w - 6, KITCHEN_CROWN_H + door_h - BAR_LEN - 4, BAR_LEN);
    pen_box(pen, 0, UPPER_H - FOOT_H, w, FOOT_H, KC_LO);
    pen_run(pen, 0, w - 1, UPPER_H - 1, KC_DK);

    const int lower_h = h - UPPER_H - TOE_H;                             /* the lower door: all the way down to the floor */
    kitchen_door_face(pen, 0, UPPER_H, w, lower_h, false);
    kitchen_bar_v(pen, w - 6, UPPER_H + 6, LOWER_BAR_LEN);
    pen_box(pen, 0, h - TOE_H, w, TOE_H, KC_TOE);                        /* the toe kick, recessed and dark */
    pen_run(pen, 0, w - 1, h - TOE_H, KC_DK);
}
