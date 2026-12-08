/*
 * room_staircase.h - The Staircase: the home's entrance hall, a room of the house (see house.h). A white panelled front
 *   door with a narrow sidelight on each side, one big black mat on light tiles, a rustic dresser (decor: he walks past in
 *   front of it, it is not solid), the child gate, and a wooden staircase that rises from the floor to a gallery over the
 *   hall, a big white door under the gallery. The room ends a little way past the front door on the left and past the big
 *   door on the right. The steps and the gallery
 *   are one-way tiles (TILE_SHELF): the floor under them is free, so he walks past the stairs and under the gallery to the
 *   far right end; a jump at the entrance of the stairs (over or under the first steps) lands him on a step and he hops up to
 *   the gallery, which ends at the same far right end. The banisters are in front of him (RoomPiece.front): he climbs behind them.
 *
 *   Its own kinds of piece (roompiece.h: the range from ROOM_KIND_STAIRCASE) are listed here, one painter each
 *   (render/room_staircase_*.c, in the table room_staircase_painters). The numbers below are where the stairs are:
 *   the renderer's painters (the stairs, the banister) lay themselves out from them, so that what is painted and
 *   what he can stand on cannot drift apart.
 */
#ifndef BERNIE_ROOM_STAIRCASE_H
#define BERNIE_ROOM_STAIRCASE_H

#include "world/house.h"

#define ROOM_STAIRCASE_COLS 38

/* The stairs, in pixels: the first step's left edge, how many steps, and the size of one (a tile). */
#define STAIRCASE_FLOOR_Y 192
#define STAIRCASE_STEP 16
#define STAIRCASE_STEPS 8
#define STAIRCASE_FOOT_X 320
#define STAIRCASE_TOP_X (STAIRCASE_FOOT_X + (STAIRCASE_STEPS - 1) * STAIRCASE_STEP)     /* the left edge of the highest step */
#define STAIRCASE_TOP_Y (STAIRCASE_FLOOR_Y - STAIRCASE_STEPS * STAIRCASE_STEP)          /* the landing's floor, and the top step's */
#define STAIRCASE_EXIT_X ((ROOM_STAIRCASE_COLS - 2) * STAIRCASE_STEP)     /* the far right end, the last two tiles, where the scene ends: reached on the floor or up on the gallery */
#define STAIRCASE_TILE_END 304         /* the light tiles end here, where the planks begin (a tile left of the first step) */
#define STAIRCASE_RAIL_H 36             /* the handrail's height above the nosing of a step, or the landing */

typedef enum StaircaseKind {
    STAIRCASE_WALL = ROOM_KIND_STAIRCASE,   /* the light wall, the textured ceiling, the skirting board */
    STAIRCASE_FLOOR,                        /* light diamond tiles by the door, dark planks beyond */
    STAIRCASE_BEAM,                         /* the boxed-in beam over the stairs */
    STAIRCASE_PICTURE,                      /* the pinwheel flower over the dresser */
    STAIRCASE_DOOR,                         /* 0: the front door with a sidelight on each side; 1: the big white door */
    STAIRCASE_MAT,                          /* the one big black door mat */
    STAIRCASE_STAIRS,                       /* the oak steps with their carpet, and the stringer */
    STAIRCASE_LANDING,                      /* the gallery's floor and its boxed edge */
    STAIRCASE_BANISTER,                     /* 0: the handrail up the flight, its newels and balusters; 1: along the gallery, off the scene */
    STAIRCASE_GATE,                         /* the child safety gate, folded at the foot of the stairs */
    STAIRCASE_DRESSER,
    STAIRCASE_BAG,                          /* the black handbag on the dresser */
    STAIRCASE_PLANT,                        /* the plant on the dresser */
    STAIRCASE_KIND_COUNT
} StaircaseKind;

const RoomDef *room_staircase(void);

#endif /* BERNIE_ROOM_STAIRCASE_H */
