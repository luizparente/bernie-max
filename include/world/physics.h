/*
 * physics.h - Axis-aligned body movement with tile collision.
 *
 * Bodies integrate their own velocity; gravity and other forces are applied
 * by the owner before calling physics_move().
 */
#ifndef BERNIE_PHYSICS_H
#define BERNIE_PHYSICS_H

#include "core/geometry.h"
#include "world/tilemap.h"

typedef struct Body {
    Vec2 pos;   /* top-left corner of the collision box */
    Vec2 size;
    Vec2 vel;   /* px/s */
} Body;

/* Which sides of the body were blocked during the last move. */
typedef struct Contacts {
    bool left;
    bool right;
    bool top;
    bool bottom;
} Contacts;

static inline Rect body_rect(const Body *body)
{
    return (Rect){ body->pos.x, body->pos.y, body->size.x, body->size.y };
}

/* A run of tiles on one row a body may pass through, as if they were air. */
typedef struct PassBand {
    bool active;
    int row;
    int col_lo, col_hi;
} PassBand;

/*
 * Moves `body` by vel * dt, resolving X then Y against solid tiles. A body
 * that is blocked along an axis is snapped flush to the tile and has that
 * velocity component zeroed. Fast bodies never tunnel through walls.
 * A one-way tile (TILE_SHELF) stops a body only coming down onto it from above (its feet at or over the tile's top
 * when the step began): it is passed going up, sideways and from below, and counts as the floor (Contacts.bottom).
 */
Contacts physics_move(const TileMap *map, Body *body, float dt);

/*
 * The same for a body that is up on one-way tiles (the steps, the counter): there every one-way tile that overlaps its
 * rows is also a wall to its sideways movement, the riser of the step it cannot walk into (it must jump and clear it). A body
 * that is on the floor uses physics_move instead, and passes through them all.
 */
Contacts physics_move_on_steps(const TileMap *map, Body *body, float dt);

/*
 * The same as physics_move for a body dropping in from above the screen (Bernie after a fall): the cave's roof
 * (TILE_ROCK) does not stop it, everything else does, so it comes through the ceiling and lands on the floor.
 */
Contacts physics_move_dropping(const TileMap *map, Body *body, float dt);

/* The same as physics_move, but the tiles in `pass` do not stop the body. */
Contacts physics_move_through(const TileMap *map, Body *body, float dt,
                              PassBand pass);

#endif /* BERNIE_PHYSICS_H */
