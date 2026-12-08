/*
 * room_kitchen_tower.c - The child's wooden learning tower: a maple platform on a box frame he can stand on (2 tiles
 *   up), a rail round three sides above it, and under it a frame with a dark back and a footrest. It is solid from
 *   the floor to the top of the platform (he cannot walk under it: he jumps it); the rail is drawn behind him.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define PLATFORM_Y 36           /* the top of the platform in the piece */
#define PLATFORM_H 16           /* one tile thick: what is solid */
#define POST_W 3

/* A maple board, lit on its top and right edges and shaded on its left and foot. */
static void board(const RoomPen *pen, int x, int y, int w, int h)
{
    pen_box(pen, x, y, w, h, KM);
    pen_run(pen, x, x + w - 1, y, KM_HI);
    pen_col(pen, x + w - 1, y, y + h - 1, KM_HI);
    pen_col(pen, x, y, y + h - 1, KM_LO);
    pen_run(pen, x, x + w - 1, y + h - 1, KM_LO);
}

void room_kitchen_tower_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    const int foot = PLATFORM_Y + PLATFORM_H;
    /* The frame under the platform: two legs, the dark back between them and the footrest across. */
    pen_box(pen, 2, foot, w - 4, h - foot, KM_DK);
    board(pen, 0, foot, POST_W, h - foot);
    board(pen, w - POST_W, foot, POST_W, h - foot);
    board(pen, 2, h - 9, w - 4, 3);
    /* The rail round the platform: two posts, a top rail and a middle rail. */
    board(pen, 0, 0, POST_W, foot);
    board(pen, w - POST_W, 0, POST_W, foot);
    board(pen, 0, 0, w, 3);
    board(pen, 0, 14, w, 2);
    board(pen, 0, 26, w, 2);
    /* The platform: a top board over a deep apron with a handhold cut in it. */
    board(pen, 0, PLATFORM_Y, w, PLATFORM_H);
    pen_box(pen, 0, PLATFORM_Y, w, 4, KM);
    pen_run(pen, 0, w - 1, PLATFORM_Y, KM_HI);
    pen_run(pen, 0, w - 1, PLATFORM_Y + 4, KM_DK);
    pen_box(pen, 9, PLATFORM_Y + 8, w - 18, 4, KM_DK);
    pen_run(pen, 9, w - 10, PLATFORM_Y + 8, KM_LO);
    pen_speckle(pen, 1, PLATFORM_Y + 5, w - 2, PLATFORM_H - 6, KM_LO, 22, 0x70e1u);   /* the grain */
    pen_speckle(pen, 1, PLATFORM_Y + 1, w - 2, 3, KM_HI, 40, 0x70e2u);
}
