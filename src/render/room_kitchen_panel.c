/*
 * room_kitchen_panel.c - What the kitchen's cabinets share: a painted door with a raised panel (its top an arch on the
 *   wall cabinets), the crown moulding of the wall cabinets and of the pantry, and the black bar handle. The light is
 *   from the upper right, as everywhere: the right and top edges of a door and of its panel are lit, the left and the
 *   bottom in shade, with a groove round the panel.
 */
#include "render/room_kitchen_painters.h"

#include "render/room_kitchen_colors.h"

#define MARGIN 3                /* from the door's edge to its panel's groove */
#define ARCH 5                  /* how many rows the panel's arched top takes */

/* How far in from the panel's sides each row of the arch starts. */
static const int k_arch[ARCH] = { 5, 3, 2, 1, 1 };

static int inset(bool arched, int row)
{
    return (arched && row >= 0 && row < ARCH) ? k_arch[row] : 0;
}

void kitchen_door_face(const RoomPen *pen, int x, int y, int w, int h, bool arched)
{
    pen_box(pen, x, y, w, h, KC);
    pen_run(pen, x, x + w - 1, y, KC_HI);
    pen_col(pen, x + w - 1, y, y + h - 1, KC_HI);
    pen_run(pen, x, x + w - 1, y + h - 1, KC_LO);
    pen_col(pen, x, y, y + h - 1, KC_DK);

    const int px = x + MARGIN + 1;                  /* the panel, inside its groove */
    const int py = y + MARGIN;
    const int pw = w - 2 * MARGIN - 2;
    const int ph = h - 2 * MARGIN;
    for (int r = 0; r < ph; r++) {
        const int left = px + inset(arched, r);
        const int right = px + pw - 1 - inset(arched, r);
        const int left_next = px + inset(arched, r + 1);          /* the arch widens as it goes down */
        const int right_next = px + pw - 1 - inset(arched, r + 1);
        pen_run(pen, left, right, py + r, KC);
        pen_dot(pen, left, py + r, KC_LO);                         /* the panel's shaded left edge, lit right edge */
        pen_dot(pen, right, py + r, KC_HI);
        pen_run(pen, left_next - 1, left - 1, py + r, KC_LO);      /* the groove round it, stepping out with the arch */
        pen_run(pen, right + 1, right_next + 1, py + r, KC_LO);
        if (r == 0) {
            pen_run(pen, left, right, py, KC_HI);                  /* the lit top of the panel, and the groove over it */
            pen_run(pen, left, right, py - 1, KC_LO);
        } else {
            const int left_up = px + inset(arched, r - 1);         /* what the arch's steps show to the light */
            const int right_up = px + pw - 1 - inset(arched, r - 1);
            pen_run(pen, left, left_up - 1, py + r, KC_HI);
            pen_run(pen, right_up + 1, right, py + r, KC_HI);
        }
    }
    pen_run(pen, px, px + pw - 1, py + ph - 1, KC_LO);              /* the shaded foot of the panel, and the groove under it */
    pen_run(pen, px, px + pw - 1, py + ph, KC_LO);
}

void kitchen_crown(const RoomPen *pen, int w)
{
    pen_box(pen, 0, 0, w, KITCHEN_CROWN_H, KC);                          /* a lit lip, a cove, a shaded underside */
    pen_run(pen, 0, w - 1, 0, KC_LO);
    pen_run(pen, 0, w - 1, 1, KC_HI);
    pen_run(pen, 0, w - 1, KITCHEN_CROWN_H - 2, KC_LO);
    pen_run(pen, 0, w - 1, KITCHEN_CROWN_H - 1, KC_DK);
}

void kitchen_bar_v(const RoomPen *pen, int x, int y, int len)
{
    pen_box(pen, x, y, 2, len, BLACK);
    pen_col(pen, x + 1, y, y + len - 1, BLACK_HI);
    pen_dot(pen, x, y + len - 1, BLACK_DK);
}

void kitchen_bar_h(const RoomPen *pen, int x, int y, int len)
{
    pen_box(pen, x, y, len, 2, BLACK);
    pen_run(pen, x, x + len - 1, y, BLACK_HI);
    pen_dot(pen, x, y + 1, BLACK_DK);
}
