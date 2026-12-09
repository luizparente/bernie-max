#include "world/room_kitchen.h"

#include "core/config.h"

/*
 * The scale is the living room's (a door 103 px tall). The kitchen is flattened into one straight view of the wall the
 * photo looks at: the counter run from the left edge (the scene ends where the cabinets do), then the tall pantry cabinet
 * with the learning tower in front of it, then the sliding door, and about 20 px of wall past it. Nothing else.
 *
 * The blocks, one character a tile (16 px; the floor's top is row 12):
 *
 *   cols  0..24   the counter, a SHELF ('=')            1 row, row 9: 3 tiles up, with 2 tiles of room under it
 *   cols  1..2    the air fryer, on the counter         1 row (a hop)
 *   cols 13..14   the coffee maker, on the counter      1 row
 *   col  17       the blender, on the counter           1 row
 *   cols 27..28   the learning tower                    2 rows, from the floor to its platform (2 up)
 *
 * The counter is one-way: a floor to stand on from above only. He walks in front of the base cabinets (they are only
 * painted) under it, upright (22 px in 32), and a plain jump from the floor goes up through it (no bump) and ends standing
 * on it (the jump is 50.4 px, its top 48 up). On top he walks the run, hops the air fryer, the coffee maker and the
 * blender, and comes off the right end; the left end is the wall of the room. The sink is flat in the counter's top (a
 * rim and a thin dark inset, nothing to see into). The way to the sliding door is the floor: under the counter, over the
 * tower (it blocks the floor, so he jumps it) and along the mat to the open half of the glass door. The wall cabinets and
 * the pantry hang or stand behind him; the faucet, the cup and the mat are only painted.
 */
static const char *const k_rows[] = {
    ".........................................",
    ".........................................",
    ".........................................",
    ".........................................",
    ".........................................",
    ".........................................",
    ".........................................",
    ".........................................",
    ".BB..........BB..B.......................",
    "=========================................",
    "...........................BB............",
    "...P.......................BB............",
    "#########################################",
    "#########################################",
};

_Static_assert(sizeof k_rows / sizeof k_rows[0] == SCREEN_H / TILE_SIZE, "the room is exactly one screen tall");
_Static_assert(ROOM_KITCHEN_COLS * TILE_SIZE >= MIN_SCREEN_W, "the narrowest screen must not be wider than the room");

/* The top of the floor (row 12). */
#define FLOOR_Y 192
#define COUNTER_Y 144           /* the top of the counter (3 tiles up) */
#define COUNTER_H 16            /* a tile thick */
#define ROOM_W (ROOM_KITCHEN_COLS * TILE_SIZE)
#define LIGHT(n) { ROOM_CEILING_LIGHT, 40 + 240 * (n), 0, 96, 100, 0, 96, 100, 0 }

/* Back to front. The numbers are pixels: x, y (top), w, h of the thing's box. */
static const RoomPiece k_pieces[] = {
    ROOM_PLAIN(KITCHEN_WALL, 0, 0, ROOM_W, FLOOR_Y, 0),
    ROOM_PLAIN(KITCHEN_FLOOR, 0, FLOOR_Y, ROOM_W, 32, 0),
    ROOM_PLAIN(KITCHEN_BACKSPLASH, 0, 96, 400, COUNTER_Y - 96, 0),
    LIGHT(0), LIGHT(1), LIGHT(2),
    ROOM_PLAIN(KITCHEN_UPPER, 0, 24, 400, 80, 0),               /* the wall cabinets: one unbroken run, edge to pantry */
    ROOM_PLAIN(KITCHEN_PANTRY, 400, 24, 48, 168, 0),            /* the tall cabinet at the end of the run, behind the tower */
    ROOM_PLAIN(KITCHEN_SLIDER, 492, 89, KITCHEN_SLIDER_W, 103, 0),
    ROOM_SHRUNK(ROOM_PLATE, 472, 130, 6, 9, 0, 9, 14),          /* the light switch beside the door */
    ROOM_PLAIN(KITCHEN_MAT, 496, FLOOR_Y + 6, 136, 12, 0),
    ROOM_PLAIN(ROOM_SHADOW, 0, FLOOR_Y, 448, 6, 0),             /* the cabinets */
    ROOM_PLAIN(ROOM_SHADOW, 432, FLOOR_Y, 32, 5, 0),            /* the tower */
    ROOM_PLAIN(KITCHEN_BASE, 0, COUNTER_Y + COUNTER_H, 64, 32, 0),
    ROOM_PLAIN(KITCHEN_DRAWERS, 64, COUNTER_Y + COUNTER_H, 48, 32, 0),
    ROOM_PLAIN(KITCHEN_BASE, 112, COUNTER_Y + COUNTER_H, 80, 32, 0),     /* under the sink */
    ROOM_PLAIN(KITCHEN_BASE, 192, COUNTER_Y + COUNTER_H, 64, 32, 0),
    ROOM_PLAIN(KITCHEN_DISHWASHER, 256, COUNTER_Y + COUNTER_H, 64, 32, 0),
    ROOM_PLAIN(KITCHEN_BASE, 320, COUNTER_Y + COUNTER_H, 80, 32, 0),
    ROOM_PLAIN(KITCHEN_COUNTER, 0, COUNTER_Y, 400, COUNTER_H, 0),
    ROOM_PLAIN(KITCHEN_SINK, 128, COUNTER_Y, 48, 4, 0),                  /* flat in the counter's top */
    ROOM_SHRUNK(KITCHEN_FAUCET, 158, COUNTER_Y - 37, 28, 37, 0, 30, 40),
    ROOM_PLAIN(KITCHEN_AIR_FRYER, 16, COUNTER_Y - 16, 32, 16, 0),
    ROOM_PLAIN(KITCHEN_COFFEE_MAKER, 208, COUNTER_Y - 16, 32, 16, 0),
    ROOM_PLAIN(KITCHEN_CUP, 250, COUNTER_Y - 7, 6, 7, 0),
    ROOM_PLAIN(KITCHEN_BLENDER, 272, COUNTER_Y - 16, 16, 16, 0),
    ROOM_PLAIN(KITCHEN_TOWER, 432, 124, 32, 68, 0),
};

static const RoomDef k_def = ROOM_DEF("kitchen", "THE KITCHEN", ROOM_KITCHEN_COLS, k_rows, k_pieces);

/* The room, for the house\'s table (house.c). */
const RoomDef *room_kitchen(void)
{
    return &k_def;
}
