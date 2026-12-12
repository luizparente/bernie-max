/*
 * level_village_sky.[ch] - The village's sky platforms (see level_village_sky.h).
 */
#include "world/level_village_sky.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "core/rng.h"
#include "items/fire_lantern.h"
#include "world/level_builder.h"

#define SKY_STREAM 0x5C71A7B9u

/* One ledge that was built: its middle column and its top row. */
typedef struct Ledge {
    int col;
    int row;
} Ledge;

#define MAX_LEDGES MAX_SPRINGS

/* The row of the street's surface in column `col` (the first ground tile from the top), or -1. */
static int street_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

/*
 * Is there room at column `col` for a spring on the street and a ledge over it? Flat street three wide under the spring and open air over it up to the top of the level,
 * and the ledge's width clear from the top down to a couple of rows under the ledge (a low house at its side does no harm). Writes the street's row.
 */
static bool room_for_ledge(const TileMap *map, int col, int *street)
{
    const int row = street_row(map, col);
    if (row < SKY_PLATFORM_CLEAR_ROWS) {
        return false;
    }
    const int ledge_row = row - SKY_PLATFORM_ROWS_UP;
    for (int dc = -SKY_PLATFORM_HALF_COLS; dc <= SKY_PLATFORM_HALF_COLS; dc++) {
        const bool middle = dc >= -1 && dc <= 1;
        if (middle && street_row(map, col + dc) != row) {
            return false;
        }
        const int clear_to = middle ? row - 1 : ledge_row + SKY_PLATFORM_SIDE_CLEAR_ROWS;
        for (int r = 0; r <= clear_to; r++) {
            if (tilemap_get(map, col + dc, r) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *street = row;
    return true;
}

/* Is `x` clear of every spring nearer than `apart` px and of every frozen villager (VILLAGER_CLEAR_PX)? */
static bool far_from_the_rest(const Level *level, float x, float apart)
{
    for (int i = 0; i < MAX_SPRINGS; i++) {
        const Spring *other = &level->springs.items[i];
        if (other->active && fabsf(other->feet.x - x) < apart) {
            return false;
        }
    }
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &level->villagers.items[i];
        if (villager->active && fabsf(villager->feet.x - x) < VILLAGER_CLEAR_PX) {
            return false;
        }
    }
    return true;
}

/* The ledge over column `col`, whose street is at `street`: the waffle shelf, and presents on its outer tiles (the middle three stay clear to land in), some of them stacked. */
static Ledge build_ledge(TileMap *map, Rng *rng, int col, int street)
{
    const int row = street - SKY_PLATFORM_ROWS_UP;
    for (int dc = -SKY_PLATFORM_HALF_COLS; dc <= SKY_PLATFORM_HALF_COLS; dc++) {
        tilemap_set(map, col + dc, row, TILE_SHELF);
        if ((dc >= -1 && dc <= 1) || !rng_percent(rng, SKY_PRESENT_PERCENT)) {
            continue;
        }
        tilemap_set(map, col + dc, row - 1, TILE_PRESENT);
        if (rng_percent(rng, SKY_STACK_PERCENT)) {
            tilemap_set(map, col + dc, row - 2, TILE_PRESENT);
        }
    }
    return (Ledge){ col, row };
}

/* Is there a ledge within SKY_FILL_GAP_COLS of column `col`? */
static bool ledge_near(const Ledge *ledges, int count, int col)
{
    for (int i = 0; i < count; i++) {
        if (abs(ledges[i].col - col) < SKY_FILL_GAP_COLS) {
            return true;
        }
    }
    return false;
}

int carve_village_sky(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    SpringField *springs = &level->springs;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SKY_STREAM));
    Ledge ledges[MAX_LEDGES];
    int count = 0;
    const int first = SPAWN_COL + VILLAGE_SPRING_START_MARGIN_COLS;
    const int last = level->village.gate_first - VILLAGE_SPRING_END_MARGIN_COLS;

    for (int i = 0; i < MAX_SPRINGS && count < MAX_LEDGES; i++) {          /* over the springs that have the room (a green one is made red: only that one throws him up to it) */
        Spring *spring = &springs->items[i];
        int street;
        const int col = (int)(spring->feet.x / (float)TILE_SIZE);
        if (!spring->active || !rng_percent(&rng, SKY_PLATFORM_PERCENT) || !room_for_ledge(map, col, &street)) {
            continue;
        }
        spring->tall = true;
        ledges[count++] = build_ledge(map, &rng, col, street);
    }
    for (int col = first; col < last && count < MAX_LEDGES; col += SKY_FILL_STEP_COLS) {   /* where the street is open and no ledge is near: a spring and a ledge of its own */
        int street;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, 0.0f };
        if (ledge_near(ledges, count, col) || !room_for_ledge(map, col, &street) ||
            !far_from_the_rest(level, feet.x, (float)(SKY_PLATFORM_APART_COLS * TILE_SIZE)) ||
            !springs_add(springs, (Vec2){ feet.x, (float)(street * TILE_SIZE) }, true)) {
            continue;
        }
        ledges[count++] = build_ledge(map, &rng, col, street);
    }
    /* The cannon: on the ledge nearest the underpass's end. */
    const float tunnel_end = (float)(level->village.tunnel_last * TILE_SIZE);
    int pick = -1;
    float best = 1.0e9f;
    for (int i = 0; i < count; i++) {
        const float away = fabsf((float)(ledges[i].col * TILE_SIZE) - tunnel_end);
        if (away < best) {
            best = away;
            pick = i;
        }
    }
    if (pick >= 0) {
        fire_lantern_pickup_set(&level->lantern, (Vec2){ ((float)(ledges[pick].col + SKY_CANNON_AT_COL) + 0.5f) * (float)TILE_SIZE, (float)(ledges[pick].row * TILE_SIZE) });
        level->lantern.cannon = true;
    }
    return count;
}
