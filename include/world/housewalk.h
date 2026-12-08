/*
 * housewalk.[ch] - The rooms of the house, linked: walking out of one into the next (`--room all`).
 *
 * The rooms are a graph: at the edge of a room (a side wall he is pushing against), or at a door (Up in
 * front of it), he leaves and arrives in the next one, with a retro dithered fade out and in between.
 * The graph is the table in housewalk.c, the user's own (2026-12-07):
 *
 *   ground floor:  kitchen <-> living room <-> staircase (on the floor, its far right)
 *   upstairs:      staircase (up on its gallery, its far right) <-> upper staircase <-> playroom,
 *                  and the bedroom through its door on the landing (Up in front of it; Up again to come out)
 *
 * The ground-floor links glue the SAME sides: leaving the staircase by its right edge he appears at the
 * living room's right edge, leaving the living room by its left he appears at the kitchen's left ("follow
 * my answers literally"). The upstairs links are the natural ones (out of the right, in at the left).
 * Every row says which side he appears on, so a side that is not what the user wants is one table edit.
 *
 * Keys held through the fade count (2026-12-08, the user: "I have to press them again for the triggers to kick in"):
 * a side leads out as soon as the fade is over and he is leaning on it, however long ago he pressed the key, and
 * Up at a doorway is a held key, not a press that has to fall in front of it. Two safeguards against going
 * straight back, which the user asked for ("only in those transitions where Bernie starts the next scene on the
 * same side of the screen that he was in the previous scene"):
 *   - a link whose arrival side is the side he left by (the ground floor's) makes the side he arrives at wait for
 *     its key to be let go once, or he would bounce between the two rooms while he holds on into the wall;
 *   - coming out of a door with Up still held does not take him straight back in: Up must be let go once.
 * Every other link (the upstairs ones, in by the opposite side) is open at once, so the far wall of the room he
 * walks across holding one key leads on at the first touch.
 *
 * This is the engine half (SDL-free); main.c asks `housewalk_darkness` for the fade, and skips game_update
 * while `housewalk_frozen`. Money, a cane and the boomerang go with him (carry.h).
 */
#ifndef BERNIE_HOUSEWALK_H
#define BERNIE_HOUSEWALK_H

#include <stdbool.h>

#include "core/input.h"
#include "world/game.h"

typedef enum HouseSide {
    HOUSE_SIDE_LEFT,
    HOUSE_SIDE_RIGHT
} HouseSide;

/* Where on the staircase he is: on the floor, or up on the gallery. Other rooms are one level. */
typedef enum HouseLevel {
    HOUSE_LEVEL_ANY,
    HOUSE_LEVEL_FLOOR,
    HOUSE_LEVEL_GALLERY
} HouseLevel;

/* A way out of a room by one of its sides. */
typedef struct HouseExit {
    HouseRoom from;
    HouseSide side;
    HouseLevel level;       /* which of the room's levels it is at */
    HouseRoom to;
    HouseSide enter;        /* the side of `to` he appears at */
    float feet_y;           /* and the height of his feet there */
} HouseExit;

/* A way through a door: Up in front of the doorway piece of `from` (kind `kind`). */
typedef struct HouseDoor {
    HouseRoom from;
    int kind;               /* the RoomPiece kind of the doorway */
    HouseRoom to;
    int to_kind;            /* where he appears: in front of that room's doorway; -1: at the room's start */
} HouseDoor;

typedef enum HouseWalkPhase {
    HOUSEWALK_PHASE_WALK,       /* playing */
    HOUSEWALK_PHASE_OUT,        /* the screen going dark: the game stands still */
    HOUSEWALK_PHASE_IN          /* the next room coming up out of the dark: playing again */
} HouseWalkPhase;

typedef struct HouseWalk {
    HouseWalkPhase phase;
    float timer;                /* seconds into OUT or IN */
    HouseRoom to;               /* where he is going (in OUT) */
    Vec2 feet;                  /* where his feet will be there */
    Facing facing;
    bool by_door;               /* the way out being taken is a door */
    int disarm;                 /* the side he arrives at when it is the side he left by: it waits for its key to be let go (-1: none) */
    bool armed_left;            /* the left wall leads out (not the side he came in by while its key is still held) */
    bool armed_right;
    bool armed_up;              /* Up was let go since he came through a door: a doorway leads in again */
} HouseWalk;

void housewalk_init(HouseWalk *walk);

/* The ways out of the house's rooms, and the doors (for tests): `count` receives how many. */
const HouseExit *housewalk_exits(int *count);
const HouseDoor *housewalk_doors(int *count);

/*
 * One tick, BEFORE game_update: notices him pushing against a side that leads on, or Up at a door, and
 * starts the fade; at the dark's end swaps the room (the game is rebuilt there, what he carries kept).
 * True on the tick the room is swapped. A NULL walk or game does nothing.
 */
bool housewalk_update(HouseWalk *walk, Game *game, const Input *input);

/* True while the game must stand still (the screen going dark). */
bool housewalk_frozen(const HouseWalk *walk);

/* How dark the screen is, 0 (not at all) .. 1 (black). */
float housewalk_darkness(const HouseWalk *walk);

#endif /* BERNIE_HOUSEWALK_H */
