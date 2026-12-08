/*
 * room_playroom_blocks.c - A pyramid of toy blocks, neatly stacked: three in the bottom row, two on them, one on top,
 *   rising to the right, each a bright colour with a shape on its face.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define BLOCK 16

typedef struct Block {
    int col;                    /* in blocks, from the left of the piece */
    int row;                    /* from the top of the piece */
    uint32_t hi;
    uint32_t face;
    uint32_t lo;
} Block;

/* A shape on a block's face: a disc, a square, a triangle, a plus, a diamond, a cross. */
static void emblem(const RoomPen *pen, int x, int y, int shape)
{
    const uint32_t ink = WHITE_HI;
    switch (shape) {
    case 0:
        pen_disc(pen, x + 8, y + 8, 3, 3, ink, ink);
        break;
    case 1:
        pen_box(pen, x + 5, y + 5, 6, 6, ink);
        break;
    case 2:
        pen_run(pen, x + 7, x + 8, y + 4, ink);
        pen_run(pen, x + 6, x + 9, y + 6, ink);
        pen_run(pen, x + 5, x + 10, y + 8, ink);
        pen_run(pen, x + 4, x + 11, y + 10, ink);
        break;
    case 3:
        pen_box(pen, x + 7, y + 4, 2, 8, ink);
        pen_box(pen, x + 4, y + 7, 8, 2, ink);
        break;
    case 4:
        pen_run(pen, x + 7, x + 8, y + 4, ink);
        pen_run(pen, x + 5, x + 10, y + 6, ink);
        pen_run(pen, x + 5, x + 10, y + 9, ink);
        pen_run(pen, x + 7, x + 8, y + 11, ink);
        break;
    default:
        pen_line(pen, x + 5, y + 5, x + 10, y + 10, ink);
        pen_line(pen, x + 10, y + 5, x + 5, y + 10, ink);
        break;
    }
}

void room_playroom_blocks_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const Block k_blocks[6] = {
        { 0, 2, 0xf27a6a, 0xd9483f, 0x9c2b32 },     /* red */
        { 1, 2, 0xffe27a, 0xf2bd34, 0xb88a22 },     /* yellow */
        { 2, 2, 0x7db4e8, 0x4d8bc9, 0x356aa0 },     /* blue */
        { 1, 1, 0x9bd872, 0x72b650, 0x4d8c3d },     /* green */
        { 2, 1, 0xffb066, 0xf08a3a, 0xb2601f },     /* orange */
        { 2, 0, 0xf2a8c0, 0xdc7a9c, 0xa04f70 },     /* pink */
    };
    for (int i = 0; i < 6; i++) {
        const Block *b = &k_blocks[i];
        const int x = b->col * BLOCK;
        const int y = b->row * BLOCK;
        pen_box(pen, x, y, BLOCK, BLOCK, b->face);
        pen_box(pen, x, y, BLOCK, 1, b->hi);                                  /* lit top and right edges */
        pen_col(pen, x + BLOCK - 1, y, y + BLOCK - 1, b->hi);
        pen_col(pen, x, y + 1, y + BLOCK - 1, b->lo);                         /* shaded left and bottom */
        pen_run(pen, x + 1, x + BLOCK - 2, y + BLOCK - 1, b->lo);
        emblem(pen, x, y, i);
    }
}
