/*
 * room_upper_staircase_door.c - The white six-panel door at the back of the landing, shut, in its casing: two columns of
 *   three raised panels (short, short, tall, as on a real one), a silver knob and the shadow of the casing on the wall.
 */
#include "render/room_upper_staircase_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_upper_staircase_colors.h"

/* One raised panel: a lit top and right edge, a shaded bottom and left one, a face a shade off the door's. */
static void panel(const RoomPen *pen, int x, int y, int w, int h)
{
    pen_box(pen, x, y, w, h, WHITE_HI);
    pen_box(pen, x + 1, y + 1, w - 2, h - 2, WHITE);
    pen_run(pen, x, x + w - 1, y, WHITE_LO);                    /* the recess is shaded at the top and the left */
    pen_col(pen, x, y, y + h - 1, WHITE_LO);
    pen_run(pen, x + 1, x + w - 1, y + h - 1, WHITE_HI);
}

void room_upper_staircase_door_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    room_upper_staircase_casing_paint(pen);
    const int ix = CASING_W;
    const int iy = CASING_W;
    const int iw = pen->w - 2 * CASING_W;
    const int ih = pen->h - CASING_W;
    pen_box(pen, ix, iy, iw, ih, WHITE);                        /* the leaf */
    pen_col(pen, ix, iy, pen->h - 1, WHITE_HI);
    pen_col(pen, ix + iw - 1, iy, pen->h - 1, WHITE_LO);

    const int pw = (iw - 15) / 2;                               /* a panel's width: two, with stiles between */
    const int top = iy + 6;
    const int usable = ih - 12;
    const int heights[3] = { usable * 25 / 100, usable * 25 / 100, usable * 50 / 100 };
    int y = top;
    for (int row = 0; row < 3; row++) {
        const int gap = 5;
        panel(pen, ix + 5, y, pw, heights[row] - gap);
        panel(pen, ix + 10 + pw, y, pw, heights[row] - gap);
        y += heights[row];
    }
    const int ly = iy + ih * 52 / 100;                          /* the knob, on the right stile */
    pen_box(pen, ix + iw - 5, ly, 3, 3, US_STEEL);
    pen_col(pen, ix + iw - 5, ly, ly + 2, US_STEEL_LO);
    pen_dot(pen, ix + iw - 3, ly, US_STEEL_HI);
}
