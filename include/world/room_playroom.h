/*
 * room_playroom.h - The Playroom: a room of the house (see house.h), the child's, recreated from a photo of it TIDIED
 *   (the real one has toys all over the floor): the polka-dot wall, the ceiling fan, the window with its white curtains,
 *   the rainbow arch over the cubby unit with its colour-coded bins, the tub on top and the pile of plush; at the left
 *   the play kitchen, the toy piano, the dolls' house, a robot, a toy fire truck and a stack of blocks.
 *
 * The toys and the furniture are the steps: truck (1 tile), blocks (1, 2, 3), the kitchen (2 then 3), the piano (2), the
 * dolls' house (2), the robot (2), the cubby unit (2) with the plush pile and the tub on it (3), and the door at the far end.
 * Its own kinds of piece (roompiece.h: the range from ROOM_KIND_PLAYROOM) are listed here, one painter each
 * (render/room_playroom_*.c, in the table room_playroom_painters).
 */
#ifndef BERNIE_ROOM_PLAYROOM_H
#define BERNIE_ROOM_PLAYROOM_H

#include "world/house.h"

#define ROOM_PLAYROOM_COLS 68

typedef enum PlayroomKind {
    PLAYROOM_WALL = ROOM_KIND_PLAYROOM,     /* the dotted wall, the textured ceiling and the skirting board */
    PLAYROOM_FLOOR,                         /* the light grey carpet */
    PLAYROOM_WINDOW,                        /* the night, a black rod and two white curtains */
    PLAYROOM_WINDOW_STICKER,                /* a Santa Claus sticker on the glass */
    PLAYROOM_WINDOW_LIGHTS,                 /* the string of Christmas lights across the window and the shiny stars hanging from it */
    PLAYROOM_RAINBOW,                       /* the arch painted on the wall */
    PLAYROOM_FAN,                           /* the ceiling fan: wooden blades, four bulbs that glow */
    PLAYROOM_TRUCK,                         /* the toy fire truck */
    PLAYROOM_BLOCKS,                        /* the pyramid of toy blocks */
    PLAYROOM_KITCHEN,                       /* the play kitchen: a counter and a tall unit with a clock */
    PLAYROOM_PIANO,                         /* the red toy piano */
    PLAYROOM_DOLLHOUSE,
    PLAYROOM_ROBOT,                         /* the white and blue robot */
    PLAYROOM_CUBBY,                         /* the long wooden unit with its colour-coded bins */
    PLAYROOM_BOOKS,                         /* a row of books on it */
    PLAYROOM_PLUSH,                         /* the pile of plush at its left end */
    PLAYROOM_TUB,                           /* the big light-blue tub on it */
    PLAYROOM_DOOR,                          /* the white door at the far end */
    PLAYROOM_KIND_COUNT
} PlayroomKind;

const RoomDef *room_playroom(void);

#endif /* BERNIE_ROOM_PLAYROOM_H */
