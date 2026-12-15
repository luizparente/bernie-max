/*
 * icicle.[ch] - The icicle clusters under Blizzard Pass's overhangs (see icicle.h).
 */
#include "world/icicle.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define ICICLE_STREAM 0x1C1C1E57u

void icicles_clear(IcicleField *icicles)
{
    memset(icicles, 0, sizeof *icicles);
}

bool icicles_add(IcicleField *icicles, float x, float top, bool drops, int variant)
{
    for (int i = 0; i < MAX_ICICLES; i++) {
        Icicle *icicle = &icicles->items[i];
        if (!icicle->active) {
            *icicle = (Icicle){ .active = true, .state = ICICLE_HANGING, .x = x, .top = top, .drops = drops, .variant = variant };
            return true;
        }
    }
    return false;
}

/* The row of the rock over `col` whose underside has open air under it and at least ICICLE_MIN_ROWS_UP rows of it over the floor, else -1. */
static int overhang_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows - 1; row++) {
        if (tilemap_get(map, col, row) == TILE_BRICK && tilemap_get(map, col, row + 1) == TILE_EMPTY) {
            int floor = row + 1;
            while (floor < map->rows && !tile_type_is_solid(tilemap_get(map, col, floor))) {
                floor++;
            }
            return floor - row > ICICLE_MIN_ROWS_UP - 1 ? row : -1;
        }
    }
    return -1;
}

int icicles_place(IcicleField *icicles, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    icicles_clear(icicles);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ ICICLE_STREAM));
    int placed = 0;
    int col = first_col;
    while (col <= last_col && placed < MAX_ICICLES) {
        const int row = overhang_row(map, col);
        if (row < 0) {
            col++;
            continue;
        }
        const bool drops = rng_percent(&rng, ICICLE_DROP_PERCENT);
        if (icicles_add(icicles, ((float)col + 0.5f) * (float)TILE_SIZE, (float)((row + 1) * TILE_SIZE), drops, rng_range(&rng, 0, 2))) {
            placed++;
        }
        col += rng_range(&rng, ICICLE_GAP_MIN_COLS, ICICLE_GAP_MAX_COLS);
    }
    return placed;
}

Rect icicle_rect(const Icicle *icicle)
{
    return (Rect){ icicle->x - ICICLE_WIDTH_PX / 2.0f, icicle->top + icicle->fell, ICICLE_WIDTH_PX, ICICLE_LENGTH_PX };
}

static void update_one(Icicle *icicle, const TileMap *map, float target_x)
{
    icicle->events = 0;
    switch (icicle->state) {
    case ICICLE_HANGING:
        if (icicle->drops && fabsf(target_x - icicle->x) <= ICICLE_TRIGGER_PX) {
            icicle->state = ICICLE_SHAKING;
            icicle->timer = 0.0f;
            icicle->events |= ICICLE_EVENT_SHAKE;
        }
        break;
    case ICICLE_SHAKING:
        icicle->timer += TICK_DT;
        if (icicle->timer >= ICICLE_SHAKE_TIME) {
            icicle->state = ICICLE_FALLING;
            icicle->events |= ICICLE_EVENT_FALL;
        }
        break;
    case ICICLE_FALLING: {
        icicle->vy += ICICLE_FALL_GRAVITY * TICK_DT;
        icicle->fell += icicle->vy * TICK_DT;
        if (tilemap_rect_is_blocked(map, icicle_rect(icicle)) || icicle->top + icicle->fell > tilemap_pixel_height(map)) {
            icicle->state = ICICLE_SHATTERED;
            icicle->events |= ICICLE_EVENT_SHATTER;
        }
        break;
    }
    case ICICLE_SHATTERED:
        icicle->active = false;
        break;
    }
}

void icicles_update(IcicleField *icicles, const TileMap *map, float target_x)
{
    for (int i = 0; i < MAX_ICICLES; i++) {
        if (icicles->items[i].active) {
            update_one(&icicles->items[i], map, target_x);
        }
    }
}

int icicles_touching(const IcicleField *icicles, Rect body)
{
    for (int i = 0; i < MAX_ICICLES; i++) {
        const Icicle *icicle = &icicles->items[i];
        if (icicle->active && icicle->state != ICICLE_SHATTERED && rect_overlaps(icicle_rect(icicle), body)) {
            return i;
        }
    }
    return -1;
}

int icicles_count(const IcicleField *icicles)
{
    int count = 0;
    for (int i = 0; i < MAX_ICICLES; i++) {
        count += icicles->items[i].active ? 1 : 0;
    }
    return count;
}
