/*
 * room_kitchen.h - The Kitchen: a room of the house (see house.h), recreated from the user's photo as a flat
 *   platformer room. The floor runs the whole way in front of the base cabinets (they are only painted: he walks in
 *   front of them, upright), and over it runs the counter, a one-way slab 3 tiles up (TILE_SHELF: he jumps up through it
 *   and stands on it; the air fryer, the coffee maker and the blender stand on it, and the sink is flat in its top).
 *   On the floor, the way on is the child's learning tower, in front of a tall pantry cabinet: he has to jump over it
 *   (it is solid from the floor to its platform). Past it is the sliding glass door, whose open half is the way out into
 *   the snow, and the room ends just after it.
 *   Its own kinds of piece (roompiece.h: the range from ROOM_KIND_KITCHEN) are listed here, one painter each
 *   (render/room_kitchen_*.c, in the table room_kitchen_painters).
 */
#ifndef BERNIE_ROOM_KITCHEN_H
#define BERNIE_ROOM_KITCHEN_H

#include "world/house.h"

#define ROOM_KITCHEN_COLS 41         /* 656 px: the cabinets at the left edge, the door and about 20 px of wall */

/* The sliding door (the KITCHEN_SLIDER piece) and its open half, the way out to the snow: Up in front of the open half leads
 * to frozen-forest (housewalk.c), and the painter paints the night there. Pixels from the left of the piece. */
#define KITCHEN_SLIDER_W 144
#define KITCHEN_SLIDER_OPEN_FROM 96
#define KITCHEN_SLIDER_OPEN_TO 140

typedef enum KitchenKind {
    KITCHEN_WALL = ROOM_KIND_KITCHEN,   /* the painted wall, the white ceiling and the skirting board */
    KITCHEN_FLOOR,                      /* the large grey marble-look tiles */
    KITCHEN_BACKSPLASH,                 /* the grey-and-white linear stone mosaic over the counter */
    KITCHEN_UPPER,                      /* a run of wall cabinets with arched doors and black bar handles */
    KITCHEN_BASE,                       /* base cabinets: raised-panel doors, a black bar each */
    KITCHEN_DRAWERS,                    /* the stack of four drawers with black bar pulls */
    KITCHEN_DISHWASHER,                 /* stainless steel with a black control panel */
    KITCHEN_COUNTER,                    /* a slab of white quartz on its rail, a tile thick: a one-way shelf he stands on */
    KITCHEN_SINK,                       /* the black sink, flat in the counter's top: its rim and a thin dark inset */
    KITCHEN_FAUCET,                     /* the tall black gooseneck */
    KITCHEN_AIR_FRYER,                  /* black, two drawers: a block on the counter */
    KITCHEN_COFFEE_MAKER,               /* a machine and its glass pot: a block on the counter */
    KITCHEN_BLENDER,                    /* a block on the counter */
    KITCHEN_CUP,                        /* the red cup (only painted: it is small) */
    KITCHEN_SLIDER,                     /* the sliding glass door: the night, the reflection, and the open half */
    KITCHEN_TOWER,                      /* the child's wooden learning tower: solid from the floor to its platform */
    KITCHEN_MAT,                        /* the black mat at the door */
    KITCHEN_PANTRY,                     /* the tall cabinet behind the tower: a wall-cabinet door over a floor-length one */
    KITCHEN_KIND_COUNT
} KitchenKind;

const RoomDef *room_kitchen(void);

#endif /* BERNIE_ROOM_KITCHEN_H */
