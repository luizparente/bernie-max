/*
 * spring.[ch] - The gumdrop springs of Gingerbread Village (see spring.h).
 */
#include "world/spring.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "world/level_builder.h"

#define SPRING_STREAM 0x5B91A6E7u

void springs_clear(SpringField *springs)
{
    memset(springs, 0, sizeof *springs);
}

bool springs_add(SpringField *springs, Vec2 feet, bool tall)
{
    for (int i = 0; i < MAX_SPRINGS; i++) {
        if (!springs->items[i].active) {
            springs->items[i] = (Spring){ .active = true, .tall = tall, .feet = feet, .squash = SPRING_SQUASH_TIME };
            return true;
        }
    }
    return false;
}

Rect spring_cap(const Spring *spring)
{
    return (Rect){ spring->feet.x - SPRING_WIDTH / 2.0f, spring->feet.y - SPRING_HEIGHT, SPRING_WIDTH, 5.0f };
}

static int street_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = street_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        if (street_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= SPRING_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int springs_place(SpringField *springs, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    springs_clear(springs);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SPRING_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SPRING_GAP_MAX_COLS - SPRING_GAP_MIN_COLS);
    while (col <= last_col && placed < MAX_SPRINGS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const bool tall = rng_percent(&rng, SPRING_RED_PERCENT);
        if (springs_add(springs, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, tall)) {
            placed++;
        }
        col += rng_range(&rng, SPRING_GAP_MIN_COLS, SPRING_GAP_MAX_COLS);
    }
    return placed;
}

void springs_update(SpringField *springs)
{
    for (int i = 0; i < MAX_SPRINGS; i++) {
        Spring *spring = &springs->items[i];
        spring->events = 0;
        spring->squash = minf(spring->squash + TICK_DT, SPRING_SQUASH_TIME);
    }
}

float springs_bounce(SpringField *springs, Rect feet, float vel_y)
{
    if (vel_y <= 0.0f) {
        return 0.0f;
    }
    for (int i = 0; i < MAX_SPRINGS; i++) {
        Spring *spring = &springs->items[i];
        if (spring->active && rect_overlaps(spring_cap(spring), feet)) {
            spring->squash = 0.0f;
            spring->events |= SPRING_EVENT_BOUNCE;
            return PLAYER_JUMP_SPEED * (float)(spring->tall ? SPRING_HIGH_BOOST_PERCENT : SPRING_LOW_BOOST_PERCENT) / 100.0f;
        }
    }
    return 0.0f;
}

int springs_count(const SpringField *springs)
{
    int count = 0;
    for (int i = 0; i < MAX_SPRINGS; i++) {
        count += springs->items[i].active ? 1 : 0;
    }
    return count;
}

float spring_squash(const Spring *spring)
{
    return 1.0f - clampf(spring->squash / SPRING_SQUASH_TIME, 0.0f, 1.0f);
}
