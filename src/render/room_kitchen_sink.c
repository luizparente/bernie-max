/*
 * room_kitchen_sink.c - The black stainless sink, flat in the counter's top as seen from the side: nothing of the
 *   inside shows, only the rim that catches the light along the counter line, a thin dark inset under it, and a
 *   brushed sheen. It is as flat as the counter (a 4 pixel strip) and he stands on it as on the rest of the slab.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

void room_kitchen_sink_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 0, 0, w, h, BLACK);
    pen_run(pen, 1, w - 2, 0, BLACK_HI);                                 /* the rim, along the counter's line */
    for (int x = 3; x < w - 3; x++) {                                    /* a diagonal sheen of brushed steel */
        if (x % 17 < 3 && bayer4(pen->wx + x, pen->wy + 1) < 8) {
            pen_dot(pen, x, 1, BLACK_HI);
        }
    }
    pen_run(pen, 0, w - 1, h - 1, BLACK_DK);                             /* the thin dark inset under it */
}
