/*
 * room_staircase_dresser.c - The rustic dresser beside the stairs: a lighter plank top, two drawers over a wide one,
 *   fronts of rough dark planks with black knobs, on short feet.
 */
#include "render/room_staircase_painters.h"

#include "render/room_staircase_colors.h"

#define TOP_H 4                 /* the top board */
#define DRAWER_H 11

/* A drawer front: dark planks (a lit edge below, a shaded one above), with a knob or two. */
static void drawer(const RoomPen *pen, int x, int y, int w, int knobs, uint32_t salt)
{
    pen_box(pen, x, y, w, DRAWER_H, DRESS);
    for (int line = 3; line < DRAWER_H; line += 3) {
        pen_run(pen, x + 1, x + w - 2, y + line, DRESS_LO);              /* the joints of the planks */
    }
    pen_speckle(pen, x, y, w, DRAWER_H, DRESS_DK, 34, salt);
    pen_speckle(pen, x, y, w, DRAWER_H, DRESS_HI, 20, salt + 1u);
    pen_run(pen, x, x + w - 1, y, DRESS_DK);                            /* the gap round the front */
    pen_col(pen, x, y, y + DRAWER_H - 1, DRESS_DK);
    pen_run(pen, x + 1, x + w - 1, y + DRAWER_H - 1, DRESS_HI);
    for (int k = 0; k < knobs; k++) {
        const int cx = x + w * (2 * k + 1) / (2 * knobs);
        pen_disc(pen, cx, y + DRAWER_H / 2, 1, 1, BLACK_HI, BLACK_DK);
    }
}

void room_staircase_dresser_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_box(pen, 2, TOP_H, pen->w - 4, pen->h - TOP_H - 3, DRESS_LO);                    /* the carcase */
    pen_box(pen, 0, 0, pen->w, TOP_H, DRESS_HI);                                         /* the top, a little proud of it */
    pen_run(pen, 0, pen->w - 1, 0, 0xc8a47a);
    pen_run(pen, 0, pen->w - 1, TOP_H - 1, DRESS);
    pen_speckle(pen, 0, 1, pen->w, TOP_H - 2, DRESS, 40, 0xd4e5u);
    const int half = (pen->w - 7) / 2;
    drawer(pen, 3, TOP_H + 1, half, 1, 0xd4e6u);
    drawer(pen, 4 + half, TOP_H + 1, half, 1, 0xd4e8u);
    drawer(pen, 3, TOP_H + DRAWER_H + 2, pen->w - 6, 2, 0xd4eau);
    pen_box(pen, 3, pen->h - 3, 5, 3, DRESS_DK);                                         /* the feet */
    pen_box(pen, pen->w - 8, pen->h - 3, 5, 3, DRESS_DK);
}
