/*
 * roompiece.h - What stands in a room (any room of the house): the pieces, in pixels, in the order they
 *   are painted (back to front). Each room's list is data in world/room_<name>.c; how a piece looks is the
 *   renderer's business (render/room_art.h, one painter per kind).
 *
 * A piece's `kind` says which painter paints it. The kinds below are the shared ones (the wall, the floor,
 * the lights, the rugs, the shadows, the doors, ... and the living room's own furniture). Every other room has a
 * range of its own, so that rooms never need to touch each other's files: the staircase's kinds are
 * ROOM_KIND_STAIRCASE + 0, + 1, ... (an enum in its own world/room_staircase.h), and its painters are
 * the table `room_staircase_painters` (render/room_staircase_art.c), indexed by `kind - ROOM_KIND_STAIRCASE`.
 */
#ifndef BERNIE_ROOMPIECE_H
#define BERNIE_ROOMPIECE_H

/* The first kind of each room's own range (a stride of 100 each). The shared kinds are below ROOM_PIECE_COUNT (< 100). */
#define ROOM_KIND_STRIDE 100
#define ROOM_KIND_STAIRCASE (1 * ROOM_KIND_STRIDE)
#define ROOM_KIND_UPPER_STAIRCASE (2 * ROOM_KIND_STRIDE)
#define ROOM_KIND_BEDROOM (3 * ROOM_KIND_STRIDE)
#define ROOM_KIND_PLAYROOM (4 * ROOM_KIND_STRIDE)
#define ROOM_KIND_KITCHEN (5 * ROOM_KIND_STRIDE)

/* The shared kinds of piece: a row in the renderer's table of painters for every one of these. */
typedef enum RoomPieceKind {
    ROOM_WALL,              /* the grey wall, the ceiling and the skirting board */
    ROOM_FLOOR,             /* the strip of grey planks he walks on */
    ROOM_CEILING_LIGHT,     /* a recessed light and the pool of light it throws on the wall */
    ROOM_WINDOW,            /* the night outside, a sheer curtain, a string of lights */
    ROOM_WREATH,
    ROOM_PICTURE,           /* the framed winter picture over the table */
    ROOM_PLATE,             /* a light switch (variant 0) or a wall socket (variant 1) */
    ROOM_LAMP,              /* the black floor lamp with two heads */
    ROOM_RUG,               /* variant 0: the grey shag rug; 1: the patterned one under the table */
    ROOM_SHADOW,            /* the dark a piece of furniture throws on the floor under it */
    ROOM_CHAIR_FRONT,       /* a chair seen from the front, pushed in behind the table */
    ROOM_TREE,              /* the slim Christmas tree, its ornaments and lights */
    ROOM_SOFA,
    ROOM_PILLOW,            /* 0 cream cable-knit, 1 HO HO HO, 2 snow house, 3 plain cream */
    ROOM_PLUSH,             /* the doll sitting on the sofa */
    ROOM_BASKET,            /* the wicker basket with the purple blanket */
    ROOM_GIFT,              /* 0 white with a red ribbon, 1 red with a white one, 2 small white */
    ROOM_CHAIR_SIDE,        /* a chair at an end of the table: 0 faces right, 1 faces left */
    ROOM_TABLE,
    ROOM_RUNNER,            /* the plaid runner over the table */
    ROOM_CUP,
    ROOM_PAPERS,
    ROOM_VASE,              /* the vase of red flowers */
    ROOM_BENCH,             /* the bench along the table */
    ROOM_DOOR,              /* the barn door and its rail */
    ROOM_PIECE_COUNT
} RoomPieceKind;

/*
 * One thing standing in the room: its box in pixels (x, y = top left, w x h), which look it has, and
 * the size its painter lays it out at (dw x dh). The furniture is drawn smaller than it was designed
 * (so that Bernie is not a speck beside it, see the scale in livingroom.c): the painter works in the
 * design size and the pen shrinks it into the box. Equal to w x h for what is not shrunk.
 */
typedef struct RoomPiece {
    int kind;                   /* a RoomPieceKind, or a kind of one room's own range (see above) */
    int x;
    int y;
    int w;
    int h;
    int variant;
    int dw;
    int dh;
    int front;                  /* 1: painted in front of Bernie (a handrail he walks behind), not behind him like the rest */
} RoomPiece;


/* A piece drawn as it is designed (what is not furniture: the wall, the floor, the rugs, the shadows). */
#define ROOM_PLAIN(kind, x, y, w, h, variant) { kind, x, y, w, h, variant, w, h, 0 }

/* A piece designed at dw x dh and drawn at w x h. */
#define ROOM_SHRUNK(kind, x, y, w, h, variant, dw, dh) { kind, x, y, w, h, variant, dw, dh, 0 }

/* A piece drawn in front of Bernie (as designed): he passes behind it. */
#define ROOM_FRONT(kind, x, y, w, h, variant) { kind, x, y, w, h, variant, w, h, 1 }

#endif /* BERNIE_ROOMPIECE_H */
