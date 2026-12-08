/*
 * room_bedroom_door.c - One leaf of the bedroom's double door, standing open into the room: seen at an angle it is
 *   narrow, its free edge (the knob's) nearer and so a little taller than the hinged one. Two columns of three
 *   raised panels, a gold knob, the hinges. Variant 0 is the right leaf, opened towards the right; variant 1 the left
 *   one, the same leaf in a mirror (its hinged edge by the doorway, its free edge towards the left).
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"
#include "render/room_colors.h"

#define SLANT 4                 /* how much lower the hinged edge's top is than the free edge's */

/* A panel: a recess, shaded on its top and right (where the light cuts across), lit on its bottom and left. */
static void panel(const RoomPen *pen, int x, int y, int w, int h)
{
    pen_box(pen, x, y, w, h, WF);
    pen_run(pen, x, x + w - 1, y, WF_LO);
    pen_col(pen, x + w - 1, y, y + h - 1, WF_LO);
    pen_run(pen, x, x + w - 2, y + h - 1, WF_HI);
    pen_col(pen, x, y + 1, y + h - 1, WF_HI);
    pen_box(pen, x + 3, y + 3, w - 6, h - 6, WF);                       /* the raised middle */
    pen_run(pen, x + 3, x + w - 4, y + 3, WF_HI);
    pen_col(pen, x + 3, y + 3, y + h - 4, WF_HI);
    pen_run(pen, x + 3, x + w - 4, y + h - 4, WF_LO);
    pen_col(pen, x + w - 4, y + 3, y + h - 4, WF_LO);
}

void room_bedroom_door_paint(const RoomPen *pen, int variant)
{
    RoomPen mirror = *pen;
    mirror.flip = variant == 1;
    pen = &mirror;
    const int w = pen->w;
    const int h = pen->h;

    /* The slab, its top edge sloping up towards the viewer. */
    for (int x = 0; x < w; x++) {
        const int top = SLANT - x * SLANT / (w - 1);
        pen_box(pen, x, top, 1, h - top, WF);
        pen_dot(pen, x, top, WF_HI);
    }
    pen_col(pen, 0, SLANT, h - 1, WF_DK);                               /* the hinged edge, in shade */
    pen_col(pen, 1, SLANT, h - 1, WF_LO);
    pen_col(pen, w - 1, 0, h - 1, WF_HI);                               /* the free edge, lit */
    pen_col(pen, w - 2, 1, h - 1, WF);

    /* The panels: two columns, three rows (short, tall, long). */
    static const int k_rows[3][2] = { { 13, 22 }, { 41, 25 }, { 72, 25 } };      /* y, height */
    for (int row = 0; row < 3; row++) {
        panel(pen, 5, k_rows[row][0], 13, k_rows[row][1]);
        panel(pen, 21, k_rows[row][0], 13, k_rows[row][1]);
    }

    /* The knob on the free edge, and the hinges on the hinged one. */
    pen_box(pen, w - 7, 56, 4, 9, WF_LO);
    pen_disc(pen, w - 6, 59, 2, 2, GOLD_HI, GOLD_LO);
    for (int i = 0; i < 3; i++) {
        const int y = i == 0 ? 14 : (i == 1 ? 50 : 88);
        pen_box(pen, 0, y, 3, 6, BLACK_HI);
        pen_col(pen, 0, y, y + 5, BLACK_LO);
    }
}
