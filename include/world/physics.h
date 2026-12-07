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
 */
Contacts physics_move(const TileMap *map, Body *body, float dt);

/* The same, but the tiles in `pass` do not stop the body. */
Contacts physics_move_through(const TileMap *map, Body *body, float dt,
                              PassBand pass);

#endif /* BERNIE_PHYSICS_H */
