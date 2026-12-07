/*
 * geometry.h - Basic 2D value types.
 *
 * Coordinate system: pixels, origin at the top-left of the screen,
 * +x to the right, +y downwards.
 */
#ifndef BERNIE_GEOMETRY_H
#define BERNIE_GEOMETRY_H

#include <stdbool.h>

typedef struct Vec2 {
    float x;
    float y;
} Vec2;

/* Axis-aligned rectangle; (x, y) is the top-left corner. */
typedef struct Rect {
    float x;
    float y;
    float w;
    float h;
} Rect;

/* Horizontal direction an entity looks at. Values double as x-axis signs. */
typedef enum Facing {
    FACING_LEFT = -1,
    FACING_RIGHT = 1
} Facing;

/* True when the interiors of `a` and `b` intersect (touching edges do not). */
static inline bool rect_overlaps(Rect a, Rect b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w &&
           a.y < b.y + b.h && b.y < a.y + a.h;
}

#endif /* BERNIE_GEOMETRY_H */
