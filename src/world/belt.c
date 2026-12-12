/*
 * belt.c - The Elf Workshop's conveyor belts (see belt.h).
 */
#include "world/belt.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define BELT_STREAM 0xB3175701u

void belts_clear(BeltField *belts)
{
    memset(belts, 0, sizeof *belts);
}

bool belts_lay(BeltField *belts, TileMap *map, int row, int first_col, int last_col, int dir, float speed, bool switching)
{
    if (last_col < first_col) {
        return false;
    }
    for (int i = 0; i < MAX_BELTS; i++) {
        Belt *belt = &belts->items[i];
        if (!belt->active) {
            *belt = (Belt){ .active = true, .first_col = first_col, .last_col = last_col, .dir = dir < 0 ? -1 : 1, .speed = speed, .switching = switching };
            for (int col = first_col; col <= last_col; col++) {
                tilemap_set(map, col, row, TILE_BELT);
            }
            return true;
        }
    }
    return false;
}

/* The surface row of `col` (its first solid ground tile) with open air for 3 rows over it, or -1. */
static int open_surface(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType tile = tilemap_get(map, col, row);
        if (tile != TILE_EMPTY && tile != TILE_LADDER) {
            if (tile != TILE_GROUND) {
                return -1;
            }
            for (int up = 1; up <= 3; up++) {
                if (row - up >= 0 && tilemap_get(map, col, row - up) != TILE_EMPTY) {
                    return -1;
                }
            }
            return row;
        }
    }
    return -1;
}

int belts_place(BeltField *belts, TileMap *map, uint32_t seed, int first_col, int last_col, int percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ BELT_STREAM));
    static const float k_speeds[3] = { BELT_SPEED_SLOW, BELT_SPEED_MEDIUM, BELT_SPEED_FAST };
    int placed = 0;
    int col = first_col;
    while (col <= last_col) {
        const int row = open_surface(map, col);
        int end = col;
        while (row >= 0 && end + 1 <= last_col && open_surface(map, end + 1) == row) {
            end++;
        }
        if (row >= 0 && end - col + 1 >= BELT_MIN_COLS) {
            const bool take = rng_percent(&rng, percent);
            const int dir = rng_percent(&rng, 50) ? 1 : -1;
            const float speed = k_speeds[rng_range(&rng, 0, 2)];
            const bool switching = rng_percent(&rng, BELT_SWITCH_PERCENT);
            if (take && belts_lay(belts, map, row, col + BELT_END_MARGIN_COLS, end - BELT_END_MARGIN_COLS, dir, speed, switching)) {
                placed++;
            }
        }
        col = end + 1;
    }
    return placed;
}

void belts_update(BeltField *belts)
{
    for (int i = 0; i < MAX_BELTS; i++) {
        Belt *belt = &belts->items[i];
        belt->events = 0;
        if (!belt->active || !belt->switching) {
            continue;
        }
        const bool was_stopped = belt_stopped(belt);
        belt->timer += TICK_DT;
        if (belt->timer >= BELT_SWITCH_PERIOD) {
            belt->timer -= BELT_SWITCH_PERIOD;
            belt->flips++;
            belt->events |= BELT_EVENT_FLIP;
        }
        if (!was_stopped && belt_stopped(belt)) {
            belt->events |= BELT_EVENT_HALT;
        }
    }
}

int belts_at(const BeltField *belts, int col)
{
    for (int i = 0; i < MAX_BELTS; i++) {
        if (belts->items[i].active && col >= belts->items[i].first_col && col <= belts->items[i].last_col) {
            return i;
        }
    }
    return -1;
}

int belt_direction(const Belt *belt)
{
    return belt->flips % 2 == 0 ? belt->dir : -belt->dir;
}

bool belt_stopped(const Belt *belt)
{
    return belt->switching && belt->timer >= BELT_SWITCH_PERIOD - BELT_SWITCH_WARN;
}

float belt_velocity(const Belt *belt)
{
    return belt_stopped(belt) ? 0.0f : (float)belt_direction(belt) * belt->speed;
}

float belts_velocity_under(const BeltField *belts, const TileMap *map, Rect body)
{
    const int col = (int)((body.x + body.w / 2.0f) / (float)TILE_SIZE);
    const int row = (int)((body.y + body.h + 1.0f) / (float)TILE_SIZE);
    if (tilemap_get(map, col, row) != TILE_BELT) {
        return 0.0f;
    }
    const int index = belts_at(belts, col);
    return index >= 0 ? belt_velocity(&belts->items[index]) : 0.0f;
}

float belts_carry_dx(const BeltField *belts, const TileMap *map, Body *body)
{
    const float v = belts_velocity_under(belts, map, body_rect(body));
    if (v == 0.0f) {
        return 0.0f;
    }
    Body moved = *body;
    moved.vel = (Vec2){ v, 0.0f };
    (void)physics_move(map, &moved, TICK_DT);
    const float dx = moved.pos.x - body->pos.x;
    body->pos.x = moved.pos.x;
    return dx;
}

float belts_carry(const BeltField *belts, const TileMap *map, Body *body)
{
    const float v = belts_velocity_under(belts, map, body_rect(body));
    (void)belts_carry_dx(belts, map, body);
    return v;
}

int belts_count(const BeltField *belts)
{
    int count = 0;
    for (int i = 0; i < MAX_BELTS; i++) {
        count += belts->items[i].active ? 1 : 0;
    }
    return count;
}
