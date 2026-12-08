/*
 * room_bedroom.h - The Bedroom: a room of the house (see house.h), recreated from the user's photo of it, tidied.
 *   Its own kinds of piece (roompiece.h: the range from ROOM_KIND_BEDROOM) are listed here, one painter each
 *   (render/room_bedroom_*.c, in the table room_bedroom_painters).
 *
 * How it plays (the plan is `k_pieces` and the ASCII in room_bedroom.c): he comes in by the double door at the left (its
 * two leaves open, one towards each side), climbs the crib's rail and walks along the bed (both 2 tiles up, one
 * run), steps up onto the black bedside table (3 tiles), and drops off its far side to the floor in front of the window
 * (hung on the wall, a curtain at each side): standing there, at BEDROOM_EXIT_X, he is out. The wall shelf over the bed (5
 * tiles up, 3 above the mattress) is an optional high ledge, a jump from the table. The room is 752 px wide: narrower
 * than a wide screen (it is centred), a short bit of wall at each end.
 */
#ifndef BERNIE_ROOM_BEDROOM_H
#define BERNIE_ROOM_BEDROOM_H

#include "world/house.h"

#define ROOM_BEDROOM_COLS 47

typedef enum BedroomKind {
    BEDROOM_WALL = ROOM_KIND_BEDROOM,   /* the taupe wall, the textured ceiling, the skirting board */
    BEDROOM_FLOOR,                      /* the light grey carpet */
    BEDROOM_LIGHT,                      /* the big flat round ceiling light and its pool of light on the wall */
    BEDROOM_DOORWAY,                    /* the opening to the landing: the banister seen beyond it */
    BEDROOM_DOOR,                       /* a white six-panel door leaf, standing open; variant 0 the right one, 1 the left (a mirror) */
    BEDROOM_CRIB,                       /* the white baby crib, pink bedding */
    BEDROOM_HEADBOARD,                  /* the bed's white headboard panel */
    BEDROOM_BED,                        /* the white platform bed, the diamond duvet, the folded throw */
    BEDROOM_PILLOW,                     /* 0 grey (dotted), 1 teal, 2 grey (piped) */
    BEDROOM_SHELF,                      /* the floating white wall shelf */
    BEDROOM_ORNAMENT,                   /* 0 little houses, 1 radio, 2 small figure, 3 lamp, 4 books */
    BEDROOM_TABLE,                      /* the small black bedside table */
    BEDROOM_WINDOW,                     /* the night, the black frame, a sheer curtain at each side, the white sill */
    BEDROOM_KIND_COUNT
} BedroomKind;

/* The way out: the middle of the window (pixels). Standing on the floor at or past this x, he is out. */
#define BEDROOM_EXIT_X 624

const RoomDef *room_bedroom(void);

#endif /* BERNIE_ROOM_BEDROOM_H */
