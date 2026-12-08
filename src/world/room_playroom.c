#include "world/room_playroom.h"

/*
 * The solid blocks ('B' is a solid the renderer draws as the toy or the furniture it is). One character a tile; the floor's
 * top is row 12 (y 192). From the start (col 5) to the door (cols 59..63):
 *
 *   cols  9..11   the toy fire truck                        1 row
 *   cols 14..16   the blocks: 1, 2 and 3 rows, rising to the right
 *   cols 19..21   the play kitchen's counter                2 rows,   cols 22..23 its tall unit: 3 rows
 *   cols 26..28   the toy piano                             2 rows
 *   cols 31..34   the dolls' house                          2 rows
 *   col  37       the robot                                 2 rows
 *   cols 39..48   the cubby unit                            2 rows;   cols 40..41 the plush pile and cols 45..47 the tub: 3
 *
 * No step is taller than 2 tiles (a jump clears 2.5), and between the toys there is carpet, so nothing can trap him.
 */
static const char *const k_rows[] = {
    "....................................................................",
    "....................................................................",
    "....................................................................",
    "....................................................................",
    "....................................................................",
    "....................................................................",
    "....................................................................",
    "....................................................................",
    "....................................................................",
    "................B.....BB................BB...BBB....................",
    "...............BB..BBBBB..BBB..BBBB..B.BBBBBBBBBB...................",
    ".....P...BBB..BBB..BBBBB..BBB..BBBB..B.BBBBBBBBBB...................",
    "####################################################################",
    "####################################################################",
};

#define FLOOR_Y 192

/* The shadow a toy throws on the carpet under it. */
#define SHADOW(x, w) ROOM_PLAIN(ROOM_SHADOW, x, FLOOR_Y, w, 5, 0)

/* Back to front: the wall and the carpet, what hangs on the wall, the shadows, then the toys and the furniture left to right. */
static const RoomPiece k_pieces[] = {
    ROOM_PLAIN(PLAYROOM_WALL, 0, 0, 1088, FLOOR_Y, 0),
    ROOM_PLAIN(PLAYROOM_FLOOR, 0, FLOOR_Y, 1088, 32, 0),
    ROOM_PLAIN(PLAYROOM_WINDOW, 320, 40, 128, 112, 0),
    ROOM_PLAIN(PLAYROOM_WINDOW_STICKER, 320, 40, 128, 112, 0),
    ROOM_PLAIN(PLAYROOM_WINDOW_LIGHTS, 320, 40, 128, 112, 0),
    ROOM_PLAIN(PLAYROOM_RAINBOW, 656, 120, 80, 40, 0),
    ROOM_PLAIN(PLAYROOM_FAN, 516, 11, 88, 34, 0),
    ROOM_PLAIN(PLAYROOM_DOOR, 944, 89, 75, 103, 0),
    ROOM_SHRUNK(ROOM_PLATE, 1036, 130, 6, 9, 0, 9, 14),
    SHADOW(144, 48), SHADOW(224, 48), SHADOW(304, 80), SHADOW(416, 48), SHADOW(496, 64), SHADOW(592, 16),
    SHADOW(624, 160), SHADOW(944, 75),
    ROOM_PLAIN(PLAYROOM_TRUCK, 144, 176, 48, 16, 0),
    ROOM_PLAIN(PLAYROOM_BLOCKS, 224, 144, 48, 48, 0),
    ROOM_PLAIN(PLAYROOM_KITCHEN, 304, 144, 80, 48, 0),
    ROOM_PLAIN(PLAYROOM_PIANO, 416, 160, 48, 32, 0),
    ROOM_PLAIN(PLAYROOM_DOLLHOUSE, 496, 160, 64, 32, 0),
    ROOM_PLAIN(PLAYROOM_ROBOT, 592, 160, 16, 32, 0),
    ROOM_PLAIN(PLAYROOM_CUBBY, 624, 160, 160, 32, 0),
    ROOM_PLAIN(PLAYROOM_BOOKS, 672, 147, 48, 13, 0),
    ROOM_PLAIN(PLAYROOM_PLUSH, 640, 134, 32, 26, 0),
    ROOM_PLAIN(PLAYROOM_TUB, 720, 144, 48, 16, 0),
};

static const RoomDef k_def = ROOM_DEF("playroom", "THE PLAYROOM", ROOM_PLAYROOM_COLS, k_rows, k_pieces);

/* The room, for the house\'s table (house.c). */
const RoomDef *room_playroom(void)
{
    return &k_def;
}
