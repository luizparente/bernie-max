/*
 * room_staircase_gate.c - The child safety gate, folded up and leant at the foot of the stairs: a pale metal post at
 *   each end and, between them, the scissor links of the fold, crossing in diamonds and pinned where they meet.
 */
#include "render/room_staircase_painters.h"

#include "render/room_staircase_colors.h"

#define LINK 8                  /* the width and height of one diamond of the fold */
#define POST_W 3

void room_staircase_gate_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int x1 = pen->w - POST_W;
    for (int y = 2; y + LINK < pen->h - 1; y += LINK) {
        for (int x = POST_W - 1; x + LINK <= x1 + 1; x += LINK) {
            pen_line(pen, x, y, x + LINK, y + LINK, 0xa3abc2);              /* the link that falls to the right: in shade */
            pen_line(pen, x + 1, y, x + LINK + 1, y + LINK, 0xc4cadb);
            pen_line(pen, x + LINK, y, x, y + LINK, 0xe6e9f2);              /* and the one that rises: lit */
            pen_line(pen, x + LINK + 1, y, x + 1, y + LINK, 0xffffff);
            pen_dot(pen, x + LINK / 2, y + LINK / 2, 0x7d849c);             /* the pin where they cross */
        }
    }
    pen_box(pen, 0, 0, POST_W, pen->h, 0xdfe3ee);                           /* the posts, lit on the right */
    pen_col(pen, 0, 0, pen->h - 1, 0xa3abc2);
    pen_col(pen, POST_W - 1, 0, pen->h - 1, 0xf6f8fc);
    pen_box(pen, x1, 0, POST_W, pen->h, 0xdfe3ee);
    pen_col(pen, x1, 0, pen->h - 1, 0xa3abc2);
    pen_col(pen, pen->w - 1, 0, pen->h - 1, 0xf6f8fc);
}
