/*
 * house.h - The house: the rooms Bernie's first stage is made of, each a hand-made flat platformer room
 *   (a living room, a staircase, an upper staircase, a bedroom, a playroom, a kitchen), still being designed
 *   and linked into one house (housewalk.h; `--stage house`, `make stage STAGE=house`).
 *
 * A room is DATA, in a file of its own (world/room_<name>.c, the living room's is livingroom.c): its solid
 * blocks (ASCII, as in levels.h: what he stands on), and its pieces (roompiece.h: what stands where, in pixels,
 * back to front). How each piece looks is the renderer's business (render/room_art.h). This file is the
 * list of the rooms and how to ask for one.
 */
#ifndef BERNIE_HOUSE_H
#define BERNIE_HOUSE_H

#include <stdbool.h>

#include "core/geometry.h"
#include "world/roompiece.h"
#include "world/tilemap.h"

typedef enum HouseRoom {
    HOUSE_LIVING_ROOM,
    HOUSE_STAIRCASE,
    HOUSE_UPPER_STAIRCASE,
    HOUSE_BEDROOM,
    HOUSE_PLAYROOM,
    HOUSE_KITCHEN,
    HOUSE_ROOM_COUNT
} HouseRoom;

/*
 * One room. `rows` is SCREEN_H / TILE_SIZE strings of `cols` characters (a room is a screen tall, and at least
 * as wide as the narrowest screen: cols * TILE_SIZE >= MIN_SCREEN_W; a room narrower than the screen is centred
 * in it with black on both sides, so a room may end where its walls do); 'P' is where he starts, as in levels.h.
 */
typedef struct RoomDef {
    const char *key;            /* an id for the tools (`render-shots DIR room KEY`) and the tests: "living-room", "upper-staircase"; not a way to start a room */
    const char *name;           /* for people */
    int cols;
    const char *const *rows;
    int row_count;
    const RoomPiece *pieces;
    int piece_count;
} RoomDef;

/* A RoomDef for static arrays `rows` and `pieces` (their lengths are worked out here). */
#define ROOM_DEF(key, name, cols, rows, pieces) \
    { key, name, cols, rows, (int)(sizeof (rows) / sizeof (rows)[0]), pieces, (int)(sizeof (pieces) / sizeof (pieces)[0]) }

/* The stage that is the whole house, stitched together (`--stage house`, `make stage STAGE=house`): not a level, no row in stage.c. */
#define HOUSE_STAGE_KEY "house"
/* The stage the house leads out to (the kitchen's door) and so the stage that begins in it: on the map, entering it starts in the house. */
#define HOUSE_FIRST_STAGE_KEY "frozen-forest"

/* The room, or NULL when `room` is not one. */
const RoomDef *house_room(HouseRoom room);

/* The room with this key; false (leaving `room` alone) when there is none. */
bool house_room_find(const char *key, HouseRoom *room);

/* The pieces of the room, in painting order; `count` (may be NULL) receives how many. NULL when `room` is not one. */
const RoomPiece *house_room_pieces(HouseRoom room, int *count);

/*
 * Builds the room's solid blocks into `map` and puts the bottom centre of the start in `spawn`. False, leaving
 * both untouched, when either is NULL, `room` is not one, or there is no memory.
 */
bool house_room_load(HouseRoom room, TileMap *map, Vec2 *spawn);

#endif /* BERNIE_HOUSE_H */
