/*
 * room_papers.c - A few sheets of paper lying on the table, one a little askew, with lines of
 *   writing. Variant 1 is the other pile.
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

void room_papers_paint(const RoomPen *pen, int variant)
{
    const int w = pen->w;
    pen_run(pen, 2, w - 1, 0, variant == 0 ? WHITE_HI : WHITE);            /* the top sheet, a little askew */
    pen_run(pen, 0, w - 3, 1, WHITE);
    pen_run(pen, 0, w - 2, 2, WHITE_LO);                                   /* the one under it */
    for (int x = 5 + variant * 2; x < w - 4; x += 4) {                     /* lines of writing */
        pen_run(pen, x, x + 1, 1, BLACK_HI);
    }
}
