/*
 * harpoon_steps.[ch] - The steps the Narwhal Harpoon leaves in a wall (see harpoon_steps.h).
 */
#include "items/harpoon_steps.h"

#include <stddef.h>

#include "core/config.h"

static void let_go(HarpoonSteps *steps, TileMap *map, HarpoonStep *step)
{
    if (tilemap_get(map, step->col, step->row) == TILE_HARPOON_STEP) {
        tilemap_set(map, step->col, step->row, TILE_EMPTY);
    }
    step->active = false;
    steps->events |= HARPOON_STEP_EVENT_GONE;
}

bool harpoon_steps_add(HarpoonSteps *steps, TileMap *map, int col, int row, int dir)
{
    if (tilemap_get(map, col, row) != TILE_EMPTY) {
        return false;
    }
    HarpoonStep *slot = NULL;
    for (int i = 0; i < HARPOON_MAX_STEPS; i++) {
        if (!steps->items[i].active) {
            slot = &steps->items[i];
            break;
        }
        if (slot == NULL || steps->items[i].age > slot->age) {
            slot = &steps->items[i];                    /* all in use: the oldest is the one to go */
        }
    }
    if (slot->active) {
        let_go(steps, map, slot);
    }
    *slot = (HarpoonStep){ .active = true, .col = col, .row = row, .dir = dir < 0 ? -1 : 1 };
    tilemap_set(map, col, row, TILE_HARPOON_STEP);
    steps->events |= HARPOON_STEP_EVENT_PLACED;
    return true;
}

void harpoon_steps_update(HarpoonSteps *steps, TileMap *map)
{
    steps->events = 0;
    for (int i = 0; i < HARPOON_MAX_STEPS; i++) {
        HarpoonStep *step = &steps->items[i];
        if (!step->active) {
            continue;
        }
        step->age += TICK_DT;
        if (step->age >= HARPOON_STEP_TIME) {
            let_go(steps, map, step);
        }
    }
}

bool harpoon_step_fading(const HarpoonStep *step)
{
    return step->active && step->age >= HARPOON_STEP_TIME - HARPOON_STEP_WARN;
}
