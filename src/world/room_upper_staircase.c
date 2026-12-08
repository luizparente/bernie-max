#include "world/room_upper_staircase.h"

#include "core/config.h"

/*
 * The landing is 20 columns (320 px) wide and, like every room, a screen tall. It is a flat floor with no platforms at all:
 * he starts at the far left, a short way in front of the bedroom's open door, and walks right, past the picture, under
 * the pendant lights and the white (closed) door, to the second light switch, where the scene ends in a short bit of wall
 * (the right end of the room: that is the end of the walk). Everything on the wall is only painted; the floor is the only
 * thing solid.
 *
 * It was 64 columns (1024 px) wide, then 45 (720 px), then 26 (416 px, with a dark doorway at the right that was its way out):
 * the user found it too much walking each time and then cut the scene at the switch, "no need for a second door on the
 * right". Everything stands a few pixels of wall from its neighbour, close to the bedroom door (no object was made smaller).
 */
static const char *const k_rows[] = {
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "...P................",
    "####################",
    "####################",
};

#define FLOOR_Y 192

_Static_assert(ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE >= MIN_SCREEN_W, "the narrowest screen must not be wider than the room");

/* Back to front: x, y (top), w, h of the thing's box in pixels. */
static const RoomPiece k_pieces[] = {
    ROOM_PLAIN(UPPER_STAIRCASE_KIND_WALL, 0, 0, 320, FLOOR_Y, 0),
    ROOM_PLAIN(UPPER_STAIRCASE_KIND_CARPET, 0, FLOOR_Y, 320, 32, 0),
    ROOM_PLAIN(UPPER_STAIRCASE_KIND_DOORWAY, 16, 88, 88, 104, 0),               /* the bedroom: its door is open */
    ROOM_PLAIN(UPPER_STAIRCASE_KIND_DOOR, 208, 88, 80, 104, 0),
    ROOM_PLAIN(UPPER_STAIRCASE_KIND_PICTURE, 116, 68, 66, 46, 0),
    ROOM_SHRUNK(ROOM_PLATE, 188, 130, 6, 9, 0, 9, 14),                          /* the light switch beside the picture */
    ROOM_SHRUNK(ROOM_PLATE, 298, 130, 6, 9, 0, 9, 14),                          /* and the one by the door: the scene ends here */
    ROOM_PLAIN(UPPER_STAIRCASE_KIND_PENDANTS, 117, 0, 160, 120, 0),
};

static const RoomDef k_def = ROOM_DEF("upper-staircase", "THE UPPER STAIRCASE", ROOM_UPPER_STAIRCASE_COLS, k_rows, k_pieces);

/* The room, for the house\'s table (house.c). */
const RoomDef *room_upper_staircase(void)
{
    return &k_def;
}
