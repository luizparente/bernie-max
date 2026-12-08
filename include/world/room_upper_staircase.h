/*
 * room_upper_staircase.h - The Upper Staircase: the landing at the top of the stairs, a room of the house (see house.h).
 *   A flat landing seen from the front, with no platforms: the open door of the bedroom at its left (where he starts), the
 *   picture, the white door and the pendant lights over them, ending in a short bit of wall just after the light switch at the right.
 *   Its own kinds of piece (roompiece.h: the range from ROOM_KIND_UPPER_STAIRCASE) are listed here, one painter each
 *   (render/room_upper_staircase_*.c, in the table room_upper_staircase_painters).
 */
#ifndef BERNIE_ROOM_UPPER_STAIRCASE_H
#define BERNIE_ROOM_UPPER_STAIRCASE_H

#include "world/house.h"

#define ROOM_UPPER_STAIRCASE_COLS 20

typedef enum UpperStaircaseKind {
    UPPER_STAIRCASE_KIND_WALL = ROOM_KIND_UPPER_STAIRCASE,  /* warm grey-beige wall, textured ceiling, white skirting board */
    UPPER_STAIRCASE_KIND_CARPET,    /* the pale grey carpet, and the honey oak along its front */
    UPPER_STAIRCASE_KIND_DOORWAY,   /* the bedroom, its door open */
    UPPER_STAIRCASE_KIND_DOOR,      /* the white six-panel door at the back */
    UPPER_STAIRCASE_KIND_PICTURE,   /* the framed sunset over the water */
    UPPER_STAIRCASE_KIND_PENDANTS   /* three wire-cage pendant lights with warm bulbs, at different heights */
} UpperStaircaseKind;

/* How many kinds there are (the rows of the painters' table). */
#define UPPER_STAIRCASE_KINDS (UPPER_STAIRCASE_KIND_PENDANTS - ROOM_KIND_UPPER_STAIRCASE + 1)

const RoomDef *room_upper_staircase(void);

#endif /* BERNIE_ROOM_UPPER_STAIRCASE_H */
