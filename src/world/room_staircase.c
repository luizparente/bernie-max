#include "world/room_staircase.h"

#include "core/config.h"

/*
 * The entrance hall, at the same scale as the living room (a door 103 px tall, Bernie 22 px, tiles of 16 px). From the
 * left: the front door with a sidelight on each side and the one big mat on the light tiles; he starts in front of it, and
 * the room ends a short way to its left. Then the dresser with the bag and the plant on it (decor, painted behind him: he
 * walks past in front of it and cannot climb it), the child gate folded at the foot of the stairs; the stairs: eight steps
 * of one tile each, the highest of them level with the gallery. The gallery is a floor one tile thick (the boxed-in beam of
 * the photo) that runs to the right wall over the big white door. The room ends a short way past the big door.
 * The banisters are in front of him (ROOM_FRONT): he climbs and walks behind their balusters.
 *
 * The steps and the gallery are ONE-WAY tiles (TILE_SHELF, '='): a floor from above only, nothing under them. So the
 * floor is free all the way along, under the stairs and under the gallery (the big door), upright, and walking on it he
 * reaches the far right end (STAIRCASE_EXIT_X) without climbing. Going up needs a jump at the entrance: the tops of
 * steps 1..3 (176, 160, 144) are under the apex of his jump (feet at 141.6), so a jump from the floor under them, or one
 * that carries him over them, comes down on a step; under the higher steps (4..8) a jump goes up through them and comes
 * back down on the floor, and a jump in front of the first step (his right edge left of x=320) does nothing. From a step he
 * hops on up (a hop clears three steps), behind the banister, to the gallery. Coming off the steps he lands on the floor.
 *
 *   cols 20..27   the steps          one '=' tile each, at its top row: row 11 (col 20) up to row 4 (col 27)
 *   cols 28..37   the gallery        one '=' row at row 4 (the floor line is row 12: row 4 is 128 px up)
 */
static const char *const k_rows[] = {
    "......................................",
    "......................................",
    "......................................",
    "......................................",
    "...........................===========",
    "..........................=...........",
    ".........................=............",
    "........................=.............",
    ".......................=..............",
    "......................=...............",
    ".....................=................",
    "......P.............=.................",
    "######################################",
    "######################################",
};

_Static_assert(sizeof k_rows / sizeof k_rows[0] == SCREEN_H / TILE_SIZE, "the room is exactly one screen tall");
_Static_assert(ROOM_STAIRCASE_COLS * TILE_SIZE >= MIN_SCREEN_W, "the room is at least as wide as the narrowest screen");
_Static_assert(STAIRCASE_STEP == TILE_SIZE && STAIRCASE_FLOOR_Y == 12 * TILE_SIZE, "the stairs are made of tiles on the floor line");

#define FLOOR_Y STAIRCASE_FLOOR_Y
#define ROOM_W (ROOM_STAIRCASE_COLS * TILE_SIZE)

/*
 * Back to front: x, y (top), w, h of each thing's box, in pixels. Nothing here is shrunk: the painters draw at the
 * size the pieces have (ROOM_PLAIN). The stairs' painters work from the numbers in room_staircase.h.
 */
static const RoomPiece k_pieces[] = {
    ROOM_PLAIN(STAIRCASE_WALL, 0, 0, ROOM_W, FLOOR_Y, 0),
    ROOM_PLAIN(STAIRCASE_FLOOR, 0, FLOOR_Y, ROOM_W, 32, 0),
    ROOM_PLAIN(ROOM_CEILING_LIGHT, 8, 0, 96, 100, 0),                   /* top left, over the hall */
    ROOM_PLAIN(STAIRCASE_BEAM, 288, 0, 280, 26, 0),
    ROOM_PLAIN(STAIRCASE_PICTURE, 236, 104, 24, 24, 0),
    ROOM_PLAIN(STAIRCASE_DOOR, 44, 85, 133, 107, 0),                    /* the front door and its two sidelights */
    ROOM_PLAIN(STAIRCASE_MAT, 52, FLOOR_Y + 15, 117, 15, 0),            /* the one big mat, in front of it */
    ROOM_PLAIN(STAIRCASE_DOOR, STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP + 25, 85, 83, 107, 1),   /* the big white door, under the gallery */
    ROOM_PLAIN(ROOM_SHADOW, 222, FLOOR_Y, 54, 5, 0),                    /* the dresser */
    ROOM_PLAIN(ROOM_SHADOW, 276, FLOOR_Y, 30, 4, 0),                    /* the gate */
    ROOM_PLAIN(STAIRCASE_STAIRS, STAIRCASE_FOOT_X, STAIRCASE_TOP_Y, STAIRCASE_STEPS * STAIRCASE_STEP,
               STAIRCASE_STEPS * STAIRCASE_STEP, 0),
    ROOM_PLAIN(STAIRCASE_LANDING, STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP, STAIRCASE_TOP_Y,
               ROOM_W - (STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP), 26, 0),
    ROOM_FRONT(STAIRCASE_BANISTER, 312, 20, 132, 172, 0),               /* up the flight: the newels at the foot and the head */
    ROOM_FRONT(STAIRCASE_BANISTER, 437, 20, ROOM_W - 437, 44, 1),       /* along the gallery and off the scene */
    ROOM_PLAIN(STAIRCASE_GATE, 278, 158, 24, 34, 0),
    ROOM_PLAIN(STAIRCASE_DRESSER, 224, 160, 48, 32, 0),
    ROOM_PLAIN(STAIRCASE_BAG, 230, 146, 20, 14, 0),
    ROOM_PLAIN(STAIRCASE_PLANT, 252, 136, 16, 24, 0),
};

static const RoomDef k_def = ROOM_DEF("staircase", "THE STAIRCASE", ROOM_STAIRCASE_COLS, k_rows, k_pieces);

/* The room, for the house\'s table (house.c). */
const RoomDef *room_staircase(void)
{
    return &k_def;
}
