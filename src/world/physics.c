#include "world/physics.h"

#include "core/config.h"
#include "core/mathutil.h"

/*
 * Largest distance covered in one sub-step. Staying below TILE_SIZE
 * guarantees a body crosses at most one tile boundary per sub-step, so
 * checking only the leading edge is enough to prevent tunnelling.
 */
#define MAX_STEP_PX ((float)TILE_SIZE / 2.0f)

/* How far under a one-way tile's top his feet may already be and still land on it (float noise, not a ledge). */
#define SHELF_LAND_SLACK 0.01f

/* What the body may pass through besides air: a band of tiles, and (dropping in from above) the cave's roof. */
typedef struct Rules {
    PassBand band;
    bool through_rock;
} Rules;

/* Solid, except where the body is allowed through. */
static bool blocks(const TileMap *map, const Rules *rules, int col, int row)
{
    const PassBand *pass = &rules->band;
    if (pass->active && row == pass->row && col >= pass->col_lo &&
        col <= pass->col_hi) {
        return false;
    }
    if (rules->through_rock && tilemap_get(map, col, row) == TILE_ROCK) {
        return false;
    }
    return tilemap_is_solid(map, col, row);
}

/* A column stops a body moving sideways: a solid tile, or (`risers`) a one-way tile too, which is then a wall. */
static bool column_blocked(const TileMap *map, const Rules *rules, int col,
                           int row_lo, int row_hi, bool risers)
{
    for (int row = row_lo; row <= row_hi; row++) {
        if (blocks(map, rules, col, row) ||
            (risers && tile_type_is_one_way(tilemap_get(map, col, row)))) {
            return true;
        }
    }
    return false;
}

static bool row_blocked(const TileMap *map, const Rules *rules, int row,
                        int col_lo, int col_hi)
{
    for (int col = col_lo; col <= col_hi; col++) {
        if (blocks(map, rules, col, row)) {
            return true;
        }
    }
    return false;
}

/* Moves along X by `dx`; returns true if a wall stopped the body. */
static bool sweep_x(const TileMap *map, const Rules *rules, Body *body,
                    float dx, bool risers)
{
    while (dx != 0.0f) {
        const float step = clampf(dx, -MAX_STEP_PX, MAX_STEP_PX);
        const bool moving_right = step > 0.0f;
        dx -= step;
        body->pos.x += step;

        const int row_lo = tile_first_overlapped(body->pos.y);
        const int row_hi = tile_last_overlapped(body->pos.y + body->size.y);
        const int col = moving_right
            ? tile_last_overlapped(body->pos.x + body->size.x)
            : tile_first_overlapped(body->pos.x);

        if (column_blocked(map, rules, col, row_lo, row_hi, risers)) {
            body->pos.x = moving_right
                ? (float)(col * TILE_SIZE) - body->size.x
                : (float)((col + 1) * TILE_SIZE);
            return true;
        }
    }
    return false;
}

/*
 * Does a one-way tile in `row` (under the columns the body spans) hold him up? Only when his feet were at or above
 * its top before this sub-step: a body rising through it, or already inside it, is not caught.
 */
static bool shelf_catches(const TileMap *map, int row, int col_lo, int col_hi,
                          float feet_before)
{
    if (feet_before > (float)(row * TILE_SIZE) + SHELF_LAND_SLACK) {
        return false;
    }
    for (int col = col_lo; col <= col_hi; col++) {
        if (tile_type_is_one_way(tilemap_get(map, col, row))) {
            return true;
        }
    }
    return false;
}

/* Moves along Y by `dy`; returns true if floor or ceiling stopped the body. */
static bool sweep_y(const TileMap *map, const Rules *rules, Body *body,
                    float dy)
{
    while (dy != 0.0f) {
        const float step = clampf(dy, -MAX_STEP_PX, MAX_STEP_PX);
        const bool moving_down = step > 0.0f;
        dy -= step;
        const float feet_before = body->pos.y + body->size.y;
        body->pos.y += step;

        const int col_lo = tile_first_overlapped(body->pos.x);
        const int col_hi = tile_last_overlapped(body->pos.x + body->size.x);
        const int row = moving_down
            ? tile_last_overlapped(body->pos.y + body->size.y)
            : tile_first_overlapped(body->pos.y);

        if (row_blocked(map, rules, row, col_lo, col_hi) ||
            (moving_down && shelf_catches(map, row, col_lo, col_hi, feet_before))) {
            body->pos.y = moving_down
                ? (float)(row * TILE_SIZE) - body->size.y
                : (float)((row + 1) * TILE_SIZE);
            return true;
        }
    }
    return false;
}

static Contacts move_body(const TileMap *map, Body *body, float dt,
                          Rules rules, bool risers)
{
    Contacts contacts = { false, false, false, false };

    if (sweep_x(map, &rules, body, body->vel.x * dt, risers)) {
        contacts.right = body->vel.x > 0.0f;
        contacts.left = body->vel.x < 0.0f;
        body->vel.x = 0.0f;
    }
    if (sweep_y(map, &rules, body, body->vel.y * dt)) {
        contacts.bottom = body->vel.y > 0.0f;
        contacts.top = body->vel.y < 0.0f;
        body->vel.y = 0.0f;
    }
    return contacts;
}

Contacts physics_move_through(const TileMap *map, Body *body, float dt,
                              PassBand pass)
{
    return move_body(map, body, dt, (Rules){ pass, false }, false);
}

Contacts physics_move_dropping(const TileMap *map, Body *body, float dt)
{
    return move_body(map, body, dt, (Rules){ { false, 0, 0, 0 }, true }, false);
}

Contacts physics_move(const TileMap *map, Body *body, float dt)
{
    return move_body(map, body, dt, (Rules){ { false, 0, 0, 0 }, false }, false);
}

Contacts physics_move_on_steps(const TileMap *map, Body *body, float dt)
{
    return move_body(map, body, dt, (Rules){ { false, 0, 0, 0 }, false }, true);
}
