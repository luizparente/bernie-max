#include "world/room_bedroom.h"

#include "core/config.h"

/*
 * The scale is the living room's (see livingroom.c): a tile is 16 px, a step is 1 tile, a jump 2 (his is 3).
 * The solid blocks, one character a tile ('B' is furniture the renderer paints as what it is):
 *
 *   row 7        cols 21..29   the wall shelf over the bed: 5 tiles up, 3 above the mattress. Its right end is 2 tiles
 *                              clear of the bedside table, so that he can jump from the table to the shelf, and a
 *                              run-and-jump onto the table never bumps his head on it.
 *   rows 10..11  cols 13..19   the crib: its rail is 2 tiles up
 *   rows 10..11  cols 20..31   the bed: the mattress top is 2 tiles up too (the plinth below it is the second tile)
 *   rows 9..11   cols 32..33   the bedside table: 3 tiles up
 *
 * so the way out is: up on the crib, along it and the bed, up on the table, down to the floor on its far side and on to
 * the window (nothing is solid under or at the window: it hangs on the wall). Walking along the mattress his head is
 * 10 px under the shelf, so the shelf never stops him. The 'P' is the start, by the door.
 */
static const char *const k_rows[] = {
    "...............................................",
    "...............................................",
    "...............................................",
    "...............................................",
    "...............................................",
    "...............................................",
    "...............................................",
    ".....................BBBBBBBBB.................",
    "...............................................",
    "................................BB.............",
    ".............BBBBBBBBBBBBBBBBBBBBB.............",
    "..........P..BBBBBBBBBBBBBBBBBBBBB.............",
    "###############################################",
    "###############################################",
};

_Static_assert(ROOM_BEDROOM_COLS * TILE_SIZE >= MIN_SCREEN_W, "the narrowest screen must not be wider than the room");

/* The top of the floor (row 12). */
#define FLOOR_Y 192
#define ROOM_W (ROOM_BEDROOM_COLS * TILE_SIZE)

/*
 * Back to front. The numbers are pixels: x, y (top), w, h of the thing's box; nothing here is shrunk: the bedroom is
 * designed at its own size. From the left: a short bit of wall (28 px), the double door (its two leaves open, one to
 * each side, x 28..164, round the doorway at x 56..136), 44 px of floor, then the crib (x 208), the bed, the bedside
 * table, the window (hung on the wall, its curtains down to the floor) and 48 px of wall. The crib's box is its rail
 * (y 160) and what peeks over it; the bed's is its mattress and its plinth; the table's is the whole cabinet; the
 * window's is the glass, the sill (y 128) and the curtains hanging from the rod to the floor.
 */
static const RoomPiece k_pieces[] = {
    ROOM_PLAIN(BEDROOM_WALL, 0, 0, ROOM_W, FLOOR_Y, 0),
    ROOM_PLAIN(BEDROOM_FLOOR, 0, FLOOR_Y, ROOM_W, 32, 0),
    ROOM_PLAIN(BEDROOM_LIGHT, 352, 0, 128, 100, 0),
    ROOM_PLAIN(BEDROOM_DOORWAY, 56, 89, 80, 103, 0),
    ROOM_PLAIN(BEDROOM_WINDOW, 544, 24, 160, 168, 0),
    ROOM_PLAIN(ROOM_SHADOW, 208, FLOOR_Y, 340, 6, 0),               /* the crib, the bed and the table */
    ROOM_PLAIN(BEDROOM_DOOR, 28, 89, 40, 103, 1),                   /* the left leaf, open towards the left... */
    ROOM_PLAIN(ROOM_SHADOW, 20, FLOOR_Y, 48, 4, 0),
    ROOM_PLAIN(BEDROOM_DOOR, 124, 89, 40, 103, 0),                  /* ...the right leaf, open towards the right */
    ROOM_PLAIN(ROOM_SHADOW, 124, FLOOR_Y, 48, 4, 0),
    ROOM_PLAIN(BEDROOM_CRIB, 208, 152, 112, 40, 0),
    ROOM_PLAIN(BEDROOM_HEADBOARD, 320, 132, 192, 28, 0),
    ROOM_PLAIN(BEDROOM_BED, 320, 160, 192, 32, 0),
    ROOM_PLAIN(BEDROOM_PILLOW, 378, 145, 22, 15, 0),
    ROOM_PLAIN(BEDROOM_PILLOW, 428, 145, 22, 15, 2),
    ROOM_PLAIN(BEDROOM_PILLOW, 398, 142, 28, 18, 1),
    ROOM_PLAIN(BEDROOM_SHELF, 336, 112, 144, 16, 0),
    ROOM_PLAIN(BEDROOM_ORNAMENT, 346, 98, 30, 14, 0),               /* the little houses... */
    ROOM_PLAIN(BEDROOM_ORNAMENT, 384, 100, 22, 12, 1),              /* ...the radio... */
    ROOM_PLAIN(BEDROOM_ORNAMENT, 416, 97, 8, 15, 2),                /* ...the small figure... */
    ROOM_PLAIN(BEDROOM_ORNAMENT, 438, 96, 10, 16, 3),               /* ...and the lamp */
    ROOM_PLAIN(BEDROOM_TABLE, 512, 144, 32, 48, 0),
    ROOM_PLAIN(BEDROOM_ORNAMENT, 514, 128, 10, 16, 3),              /* a lamp... */
    ROOM_PLAIN(BEDROOM_ORNAMENT, 526, 136, 16, 8, 4),               /* ...and a stack of books on the table */
};

static const RoomDef k_def = ROOM_DEF("bedroom", "THE BEDROOM", ROOM_BEDROOM_COLS, k_rows, k_pieces);

/* The room, for the house\'s table (house.c). */
const RoomDef *room_bedroom(void)
{
    return &k_def;
}
