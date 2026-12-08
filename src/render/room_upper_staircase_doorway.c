/*
 * room_upper_staircase_doorway.c - An opening in the landing's wall, in its white casing: the bedroom,
 *   a pale blue room with a dresser and its door standing open (a white leaf foreshortened at the right jamb).
 */
#include "render/room_upper_staircase_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_upper_staircase_colors.h"

#define LEAF_W 26               /* the open door, seen at an angle */

/* The bedroom's door standing open: a leaf hinged at the right jamb, its free edge nearer the left and farther away. */
static void open_leaf(const RoomPen *pen)
{
    const int hinge = pen->w - CASING_W - 1;
    const int top = CASING_W;
    for (int i = 0; i < LEAF_W; i++) {
        const int x = hinge - i;
        const int y0 = top + i * 9 / LEAF_W;                                       /* the top edge sinks away from the jamb */
        const int y1 = pen->h - 1 - i * 5 / LEAF_W;
        const bool edge = i < 2 || i >= LEAF_W - 2;
        pen_col(pen, x, y0, y1, edge ? WHITE_LO : (i < 8 ? WHITE : WHITE_HI));
        if (!edge && i % 5 == 3) {                                                 /* the panels: an upper and a lower one */
            const int span = y1 - y0;
            pen_col(pen, x, y0 + span * 12 / 100, y0 + span * 42 / 100, WHITE_LO);
            pen_col(pen, x, y0 + span * 52 / 100, y0 + span * 88 / 100, WHITE_LO);
        }
    }
    pen_box(pen, hinge - LEAF_W + 3, pen->h / 2 + 4, 2, 2, BLACK_HI);               /* the knob */
}

/* The room beyond: pale blue wall, white skirting, grey carpet, a dresser and a little picture. */
static void bedroom(const RoomPen *pen)
{
    const int ox = CASING_W;
    const int iw = pen->w - 2 * CASING_W;
    const int floor = pen->h - 14;
    pen_ramp(pen, ox, CASING_W, iw, pen->h - CASING_W, US_BLUE_HI, US_BLUE_LO, 4);
    pen_box(pen, ox, floor - 4, iw, 4, BOARD);                                       /* the skirting board */
    pen_run(pen, ox, ox + iw - 1, floor - 4, BOARD_HI);
    pen_ramp(pen, ox, floor, iw, 14, US_CARPET, US_CARPET_LO, 3);                    /* the carpet */
    pen_box(pen, ox, floor - 30, 26, 30, WHITE_LO);                                  /* the dresser: a body, its top, two drawers */
    pen_box(pen, ox, floor - 30, 26, 3, WHITE);
    pen_run(pen, ox, ox + 25, floor - 18, WHITE_DK);
    pen_run(pen, ox + 10, ox + 15, floor - 24, WHITE_DK);
    pen_run(pen, ox + 10, ox + 15, floor - 12, WHITE_DK);
    pen_box(pen, ox + 6, floor - 52, 14, 12, WHITE);                                 /* a little picture above it */
    pen_box(pen, ox + 8, floor - 50, 10, 8, US_BLUE_LO);
    open_leaf(pen);
}

void room_upper_staircase_doorway_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    room_upper_staircase_casing_paint(pen);
    bedroom(pen);
}
