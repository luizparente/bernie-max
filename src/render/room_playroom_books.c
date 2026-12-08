/*
 * room_playroom_books.c - A row of picture books standing on the cubby unit, between the plush and the tub, each its own
 *   colour and height, one leaning on the next, and a small cardboard box.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

typedef struct Book {
    int x;
    int w;
    int h;
    uint32_t cover;
    uint32_t spine;
} Book;

void room_playroom_books_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const Book k_books[7] = {
        { 2, 4, 11, 0xdc7a9c, 0xa04f70 },
        { 6, 3, 9, 0xf2bd34, 0xb88a22 },
        { 9, 4, 10, 0x4d8bc9, 0x356aa0 },
        { 13, 3, 11, 0x72b650, 0x4d8c3d },
        { 16, 4, 8, 0xd9483f, 0x9c2b32 },
        { 20, 3, 10, 0x58a5a0, 0x3e8281 },
        { 23, 4, 9, 0xf0dcb6, 0xb09a6c },
    };
    for (int i = 0; i < 7; i++) {
        const Book *b = &k_books[i];
        pen_box(pen, b->x, pen->h - b->h, b->w, b->h, b->cover);
        pen_col(pen, b->x, pen->h - b->h, pen->h - 1, b->spine);
        pen_run(pen, b->x, b->x + b->w - 1, pen->h - b->h, WHITE_HI);          /* the pages' edge */
    }
    pen_box(pen, 30, pen->h - 8, 14, 8, WICKER);                         /* a box with its lid */
    pen_box(pen, 29, pen->h - 9, 16, 3, WICKER_HI);
    pen_run(pen, 30, 43, pen->h - 1, WICKER_LO);
    pen_box(pen, 35, pen->h - 5, 4, 2, WICKER_DK);
}
