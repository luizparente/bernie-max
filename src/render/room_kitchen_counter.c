/*
 * room_kitchen_counter.c - A slab of white quartz, 6 pixels thick, on a white rail under it that makes up the rest
 *   of the tile (the slab he stands on is a whole tile thick): a bright lit top (the line he stands on), a faint grey
 *   vein through it, a shaded front edge and a dark underside, its corners cut a pixel; the rail is the cabinets'
 *   face frame in shade under the overhang, with a dark line where the counter ends.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define SLAB_H 6

void room_kitchen_counter_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = SLAB_H;
    pen_box(pen, 0, 0, w, h, KQ);
    pen_run(pen, 1, w - 2, 0, KQ_HI);
    pen_run(pen, 0, w - 1, 1, KQ_HI);
    pen_run(pen, 0, w - 1, h - 2, KQ_LO);
    pen_run(pen, 1, w - 2, h - 1, KQ_VEIN);
    pen_col(pen, 0, 1, h - 2, KQ_LO);
    pen_col(pen, w - 1, 1, h - 2, KQ_HI);
    pen_speckle(pen, 1, 2, w - 2, h - 4, KQ_VEIN, 14, 0xc0a1u);          /* the grey veins: a speckle and short slants */
    for (int x = 6; x < w - 8; x += 26 + (int)(hash2(x, 0, 0xc0a2u) % 20u)) {
        pen_line(pen, x, 3, x + 5, 4, KQ_VEIN);
        pen_line(pen, x + 5, 4, x + 7, 2, KQ_LO);
    }
    pen_dot(pen, 0, 0, KQ_VEIN);                                         /* the corners cut a pixel */
    pen_dot(pen, w - 1, 0, KQ_VEIN);
    pen_box(pen, 0, SLAB_H, w, pen->h - SLAB_H, KC);                     /* the rail under the slab, in its shadow */
    pen_run(pen, 0, w - 1, SLAB_H, KC_DK);
    pen_run(pen, 0, w - 1, SLAB_H + 1, KC_LO);
    pen_col(pen, 0, SLAB_H, pen->h - 1, KC_DK);
    pen_run(pen, 0, w - 1, pen->h - 1, KC_LO);
}
