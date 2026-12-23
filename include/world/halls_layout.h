/*
 * halls_layout.h - Where the Snow Queen's Halls' set pieces were laid into the floor (level_halls.c): the parts the generator builds once each, in the order of the palace. No SDL.
 */
#ifndef BERNIE_HALLS_LAYOUT_H
#define BERNIE_HALLS_LAYOUT_H

#define MAX_HALLS_PARTS 24

typedef enum HallsPartKind {
    HPART_STAIRS,           /* the Grand Entrance Hall's sweeping staircases: up, a balcony, down */
    HPART_PANEL,            /* a passage shut by a sliding mirror panel, its lever before it */
    HPART_COIN_ROOM,        /* a flat stretch with a mirror warp to a coin room over it */
    HPART_ALCOVE,           /* the end of the Hall of Mirrors: the Sunlight Hand Mirror on its cushion, and the first prism socket */
    HPART_CHASM,            /* a chasm crossed on a swinging chandelier */
    HPART_CONSERVATORY,     /* the hidden Frozen Conservatory over a flat stretch */
    HPART_CLIMB,            /* mirrored stairs, one row up */
    HPART_PLATFORMS,        /* a chasm crossed on floating crystal platforms that rise and fall */
    HPART_LIFT,             /* a glass lift up to a balcony of coins */
    HPART_CRUMBLE,          /* crumbling ice ledges over a gap */
    HPART_DOORS,            /* the throne terrace: the doors and the pole */
    HPART_KIND_COUNT
} HallsPartKind;

typedef struct HallsPart {
    HallsPartKind kind;
    int col;                /* its first column... */
    int cols;               /* ...how many... */
    int row;                /* ...and the floor's surface row as it begins */
} HallsPart;

typedef struct HallsLayout {
    HallsPart parts[MAX_HALLS_PARTS];
    int part_count;
    int next;               /* the next part of the plan to be laid (level_halls.c) */
} HallsLayout;

#endif /* BERNIE_HALLS_LAYOUT_H */
