/*
 * press.c - The Elf Workshop's stamping presses (see press.h).
 */
#include "world/press.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define PRESS_STREAM    0x9AE55EC1u
#define WARN_DIP_PX     5.0f        /* how far the plate dips as it shudders */
#define LOW_ENOUGH_PX   30.0f       /* the plate shoves him once its bottom is this near the floor */

void presses_clear(PressField *presses)
{
    memset(presses, 0, sizeof *presses);
}

bool presses_add(PressField *presses, Vec2 base, float phase)
{
    for (int i = 0; i < MAX_PRESSES; i++) {
        if (!presses->items[i].active) {
            presses->items[i] = (Press){ .active = true, .base = base, .phase = phase };
            return true;
        }
    }
    return false;
}

static bool floor_is_open(const TileMap *map, int col, int *surface)
{
    int row = -1;
    for (int r = 0; r < map->rows && row < 0; r++) {
        const TileType tile = tilemap_get(map, col, r);
        row = (tile == TILE_GROUND || tile == TILE_BELT) ? r : -1;
    }
    if (row < 0) {
        return false;
    }
    for (int up = 1; up <= PRESS_RAISED_ROWS + 1; up++) {
        if (row - up < 0 || tilemap_get(map, col, row - up) != TILE_EMPTY) {
            return false;
        }
    }
    *surface = row;
    return true;
}

static bool line_is_good(const TileMap *map, int col, int *surface)
{
    int first;
    if (!floor_is_open(map, col, &first)) {
        return false;
    }
    for (int i = 1; i < 3; i++) {
        int row;
        if (!floor_is_open(map, col + i * PRESS_LINE_SPACING_COLS, &row) || row != first) {
            return false;
        }
    }
    *surface = first;
    return true;
}

int presses_place(PressField *presses, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ PRESS_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, PRESS_GAP_MIN_COLS / 2);
    while (col + 2 * PRESS_LINE_SPACING_COLS <= last_col && placed + 3 <= MAX_PRESSES) {
        int row;
        if (!line_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const float start = rng_float(&rng, 0.0f, PRESS_PERIOD);
        for (int i = 0; i < 3; i++) {
            const Vec2 base = { ((float)(col + i * PRESS_LINE_SPACING_COLS) + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
            if (presses_add(presses, base, fmodf(start + (float)i * PRESS_STAGGER, PRESS_PERIOD))) {
                placed++;
            }
        }
        col += 2 * PRESS_LINE_SPACING_COLS + rng_range(&rng, PRESS_GAP_MIN_COLS, PRESS_GAP_MAX_COLS) * gap_percent / 100;
    }
    return placed;
}

PressState press_state(const Press *press)
{
    const float at = press->phase;
    if (at < PRESS_WAIT_TIME) {
        return PRESS_WAITING;
    }
    if (at < PRESS_WAIT_TIME + PRESS_WARN_TIME) {
        return PRESS_WARNING;
    }
    return at < PRESS_WAIT_TIME + PRESS_WARN_TIME + PRESS_SLAM_HOLD ? PRESS_SLAMMED : PRESS_RISING;
}

float press_plate_bottom(const Press *press)
{
    const float raised = press->base.y - (float)(PRESS_RAISED_ROWS * TILE_SIZE);
    switch (press_state(press)) {
    case PRESS_WAITING:
        return raised;
    case PRESS_WARNING:
        return raised + WARN_DIP_PX * (press->phase - PRESS_WAIT_TIME) / PRESS_WARN_TIME;
    case PRESS_SLAMMED:
        return press->base.y;
    case PRESS_RISING:
    default: {
        const float u = (press->phase - (PRESS_PERIOD - PRESS_RISE_TIME)) / PRESS_RISE_TIME;
        return press->base.y + (raised - press->base.y) * clampf(u, 0.0f, 1.0f);
    }
    }
}

Rect press_plate_rect(const Press *press)
{
    const float bottom = press_plate_bottom(press);
    return (Rect){ press->base.x - PRESS_WIDTH / 2.0f, bottom - PRESS_PLATE_HEIGHT, PRESS_WIDTH, PRESS_PLATE_HEIGHT };
}

void presses_update(PressField *presses)
{
    for (int i = 0; i < MAX_PRESSES; i++) {
        Press *press = &presses->items[i];
        press->events = 0;
        if (!press->active) {
            continue;
        }
        const PressState before = press_state(press);
        press->phase += TICK_DT;
        if (press->phase >= PRESS_PERIOD) {
            press->phase -= PRESS_PERIOD;
        }
        const PressState after = press_state(press);
        if (before != after) {
            press->events |= after == PRESS_WARNING ? PRESS_EVENT_WARN : (after == PRESS_SLAMMED ? PRESS_EVENT_SLAM : (after == PRESS_RISING ? PRESS_EVENT_RISE : 0));
        }
    }
}

int presses_touching(const PressField *presses, Rect body)
{
    for (int i = 0; i < MAX_PRESSES; i++) {
        const Press *press = &presses->items[i];
        if (press->active && press->base.y - press_plate_bottom(press) < LOW_ENOUGH_PX && rect_overlaps(press_plate_rect(press), body)) {
            return i;
        }
    }
    return -1;
}

int presses_count(const PressField *presses)
{
    int count = 0;
    for (int i = 0; i < MAX_PRESSES; i++) {
        count += presses->items[i].active ? 1 : 0;
    }
    return count;
}
