#include "world/physics.h"

#include "core/config.h"
#include "core/mathutil.h"

/*
 * Largest distance covered in one sub-step. Staying below TILE_SIZE
 * guarantees a body crosses at most one tile boundary per sub-step, so
 * checking only the leading edge is enough to prevent tunnelling.
 */
#define MAX_STEP_PX ((float)TILE_SIZE / 2.0f)

/* Solid, except where the body is allowed through. */
static bool blocks(const TileMap *map, const PassBand *pass, int col, int row)
{
    if (pass->active && row == pass->row && col >= pass->col_lo &&
        col <= pass->col_hi) {
        return false;
    }
    return tilemap_is_solid(map, col, row);
}

static bool column_blocked(const TileMap *map, const PassBand *pass, int col,
                           int row_lo, int row_hi)
{
    for (int row = row_lo; row <= row_hi; row++) {
        if (blocks(map, pass, col, row)) {
            return true;
        }
    }
    return false;
}

static bool row_blocked(const TileMap *map, const PassBand *pass, int row,
                        int col_lo, int col_hi)
{
    for (int col = col_lo; col <= col_hi; col++) {
        if (blocks(map, pass, col, row)) {
            return true;
        }
    }
    return false;
}

/* Moves along X by `dx`; returns true if a wall stopped the body. */
static bool sweep_x(const TileMap *map, const PassBand *pass, Body *body,
                    float dx)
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

        if (column_blocked(map, pass, col, row_lo, row_hi)) {
            body->pos.x = moving_right
                ? (float)(col * TILE_SIZE) - body->size.x
                : (float)((col + 1) * TILE_SIZE);
            return true;
        }
    }
    return false;
}

/* Moves along Y by `dy`; returns true if floor or ceiling stopped the body. */
static bool sweep_y(const TileMap *map, const PassBand *pass, Body *body,
                    float dy)
{
    while (dy != 0.0f) {
        const float step = clampf(dy, -MAX_STEP_PX, MAX_STEP_PX);
        const bool moving_down = step > 0.0f;
        dy -= step;
        body->pos.y += step;

        const int col_lo = tile_first_overlapped(body->pos.x);
        const int col_hi = tile_last_overlapped(body->pos.x + body->size.x);
        const int row = moving_down
            ? tile_last_overlapped(body->pos.y + body->size.y)
            : tile_first_overlapped(body->pos.y);

        if (row_blocked(map, pass, row, col_lo, col_hi)) {
            body->pos.y = moving_down
                ? (float)(row * TILE_SIZE) - body->size.y
                : (float)((row + 1) * TILE_SIZE);
            return true;
        }
    }
    return false;
}

Contacts physics_move_through(const TileMap *map, Body *body, float dt,
                              PassBand pass)
{
    Contacts contacts = { false, false, false, false };

    if (sweep_x(map, &pass, body, body->vel.x * dt)) {
        contacts.right = body->vel.x > 0.0f;
        contacts.left = body->vel.x < 0.0f;
        body->vel.x = 0.0f;
    }
    if (sweep_y(map, &pass, body, body->vel.y * dt)) {
        contacts.bottom = body->vel.y > 0.0f;
        contacts.top = body->vel.y < 0.0f;
        body->vel.y = 0.0f;
    }
    return contacts;
}

Contacts physics_move(const TileMap *map, Body *body, float dt)
{
    return physics_move_through(map, body, dt, (PassBand){ false, 0, 0, 0 });
}
