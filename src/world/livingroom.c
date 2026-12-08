#include "world/livingroom.h"

#include "core/config.h"

/*
 * The scale. Bernie is 22 px tall, and the room is as tall as the screen (224 px), so the furniture
 * drawn at the size of a real living room (a door 154 px tall) made him a speck. Everything is drawn
 * at about two thirds of that (a door 103 px, the user's choice of 2026-12-07: "about 65%"; it need not
 * be human scale, only not so far off): each piece has the size its painter lays it out at (`dw`,
 * `dh`) and the smaller size it has here (`w`, `h`), and the pen maps one into the other. What he
 * stands on is made of 16 px tiles, so the heights that matter are whole tiles: the sofa's seat is
 * 2 tiles (32 px) up, the presents 1 and 2. The chairs and the table were then made a fifth smaller
 * (2026-12-07): a chair's seat is 1 tile up and the table top 2, which is smaller than the tiles
 * allow if they stand on the floor line (a table of 38 px has its top between two rows of tiles), so
 * the dining set stands 8 px nearer the viewer, on the floor strip below the line he walks on: its
 * feet are at y 200 (FLOOR_Y + 8), and its tops fall on the tiles (the table's at 160, the seats' at 176).
 */

/*
 * The solid blocks, one character a tile (see tilemap.h; 'B' is a solid the renderer draws as
 * the furniture it is, not as a brick). Every column is 16 px and the floor's top is row 12, so a
 * block's height is easy to read: two rows is 32 px, a jump away (his is 50).
 *
 *   cols  0..1    the basket                            2 rows
 *   cols 13..20   the sofa (arms and seat, one slab)    2 rows
 *   cols 21..23   the presents: 2 rows and 1 beside the sofa, then 1 row
 *   cols 28..29   a chair's seat                         1 row, 1 up
 *   cols 30..36   the table (he can duck under it)      1 row, 2 up
 *   cols 37..38   the other chair's seat                1 row, 1 up
 *
 * so the way to the door is: over the basket (or round it), the sofa, the presents, up the chair
 * to the table, along it, down the other chair. The 'P' is the start.
 */
static const char *const k_room[] = {
    "................................................................",
    "................................................................",
    "................................................................",
    "................................................................",
    "................................................................",
    "................................................................",
    "................................................................",
    "................................................................",
    "................................................................",
    "................................................................",
    "BB...........BBBBBBBBB........BBBBBBB...........................",
    "BB...P.......BBBBBBBBBBB....BB.......BB.........................",
    "################################################################",
    "################################################################",
};

#define ROOM_ROWS ((int)(sizeof k_room / sizeof k_room[0]))

_Static_assert(ROOM_ROWS == SCREEN_H / TILE_SIZE, "the room is exactly one screen tall");
_Static_assert(LIVING_ROOM_COLS * TILE_SIZE >= MAX_SCREEN_W, "the widest screen must not show past the room");

/* The top of the floor (row 12), for the table below. */
#define FLOOR_Y 192

#define LIGHT(n) { ROOM_CEILING_LIGHT, 16 + 128 * (n), 0, 96, 100, 0, 96, 100, 0 }

/*
 * Back to front. The numbers are pixels: x, y (top), w, h of the thing's box. The sofa's box
 * is its back as well (y 128), its seat is the slab (y 160); the table's box is its legs as well
 * (y 144 to the floor), its top is the beam of blocks; and so on.
 */
static const RoomPiece k_pieces[] = {
    ROOM_PLAIN(ROOM_WALL, 0, 0, 1024, FLOOR_Y, 0),
    ROOM_PLAIN(ROOM_FLOOR, 0, FLOOR_Y, 1024, 32, 0),
    LIGHT(0), LIGHT(1), LIGHT(2), LIGHT(3), LIGHT(4), LIGHT(5), LIGHT(6), LIGHT(7),
    ROOM_SHRUNK(ROOM_WINDOW, 24, 88, 104, 73, 0, 160, 112),
    ROOM_SHRUNK(ROOM_WREATH, 68, 62, 17, 17, 0, 26, 26),
    ROOM_PLAIN(ROOM_PICTURE, 512, 62, 48, 35, 0),
    ROOM_SHRUNK(ROOM_PLATE, 436, 130, 6, 9, 0, 9, 14),
    ROOM_SHRUNK(ROOM_PLATE, 436, 165, 6, 8, 1, 9, 12),
    ROOM_SHRUNK(ROOM_DOOR, 757, 89, 150, 103, 0, 224, 154),      /* the pair of barn doors, one wardrobe (two leaves, one rail) */
    ROOM_SHRUNK(ROOM_LAMP, 148, 88, 26, 104, 0, 40, 160),
    ROOM_PLAIN(ROOM_RUG, 196, FLOOR_Y + 2, 176, 22, 0),
    ROOM_PLAIN(ROOM_RUG, 468, FLOOR_Y + 4, 136, 16, 1),
    ROOM_PLAIN(ROOM_SHADOW, 148, FLOOR_Y, 26, 6, 0),         /* the lamp */
    ROOM_PLAIN(ROOM_SHADOW, 0, FLOOR_Y, 36, 6, 0),           /* the basket */
    ROOM_PLAIN(ROOM_SHADOW, 214, FLOOR_Y, 172, 6, 0),        /* the sofa and the presents */
    ROOM_PLAIN(ROOM_SHADOW, 331, FLOOR_Y, 78, 7, 0),         /* the tree */
    ROOM_PLAIN(ROOM_SHADOW, 444, FLOOR_Y + 5, 40, 5, 0),     /* the chair at the left end */
    ROOM_PLAIN(ROOM_SHADOW, 484, FLOOR_Y + 5, 112, 6, 0),    /* the table and the bench */
    ROOM_PLAIN(ROOM_SHADOW, 588, FLOOR_Y + 5, 40, 5, 0),     /* the chair at the right end */
    ROOM_PLAIN(ROOM_SHADOW, 757, FLOOR_Y, 150, 5, 0),        /* the doors */
    ROOM_SHRUNK(ROOM_CHAIR_FRONT, 502, 141, 22, 51, 0, 40, 88),
    ROOM_SHRUNK(ROOM_CHAIR_FRONT, 546, 141, 22, 51, 0, 40, 88),
    ROOM_PLAIN(ROOM_TREE, 334, 28, 72, 164, 0),               /* drawn as designed (it was 48 x 109, 50% bigger since) */
    ROOM_SHRUNK(ROOM_SOFA, 208, 128, 128, 64, 0, 192, 96),
    ROOM_SHRUNK(ROOM_PILLOW, 220, 137, 20, 23, 0, 30, 34),
    ROOM_SHRUNK(ROOM_PILLOW, 239, 139, 20, 21, 1, 30, 32),
    ROOM_SHRUNK(ROOM_PLUSH, 261, 147, 12, 13, 0, 18, 20),
    ROOM_SHRUNK(ROOM_PILLOW, 275, 140, 20, 20, 2, 30, 30),
    ROOM_SHRUNK(ROOM_PILLOW, 297, 139, 23, 21, 3, 34, 32),
    ROOM_SHRUNK(ROOM_BASKET, 0, 152, 32, 40, 0, 48, 60),
    ROOM_PLAIN(ROOM_GIFT, 336, 176, 32, 16, 0),
    ROOM_PLAIN(ROOM_GIFT, 336, 160, 16, 16, 1),
    ROOM_PLAIN(ROOM_GIFT, 368, 176, 16, 16, 2),
    ROOM_SHRUNK(ROOM_CHAIR_SIDE, 448, 149, 32, 51, 0, 48, 96),
    ROOM_SHRUNK(ROOM_CHAIR_SIDE, 592, 149, 32, 51, 1, 48, 96),
    ROOM_SHRUNK(ROOM_TABLE, 480, 160, 112, 40, 0, 208, 64),
    ROOM_SHRUNK(ROOM_RUNNER, 484, 158, 104, 11, 0, 192, 21),
    ROOM_SHRUNK(ROOM_CUP, 498, 152, 6, 7, 0, 10, 12),
    ROOM_SHRUNK(ROOM_CUP, 506, 153, 6, 6, 0, 10, 12),
    ROOM_SHRUNK(ROOM_PAPERS, 512, 157, 18, 2, 0, 22, 3),
    ROOM_SHRUNK(ROOM_PAPERS, 558, 157, 18, 2, 1, 22, 3),
    ROOM_SHRUNK(ROOM_VASE, 530, 134, 22, 25, 0, 40, 46),
    ROOM_SHRUNK(ROOM_BENCH, 492, 185, 88, 15, 0, 160, 28),
};

static const RoomDef k_def = ROOM_DEF("living-room", "LIVING ROOM", LIVING_ROOM_COLS, k_room, k_pieces);

/* The room, for the house\'s table (house.c). */
const RoomDef *room_living_room(void)
{
    return &k_def;
}
