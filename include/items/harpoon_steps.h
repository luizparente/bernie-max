/*
 * harpoon_steps.[ch] - The steps the Narwhal Harpoon leaves in a wall.
 *
 * A harpoon that bites into a wall stays there HARPOON_STEP_TIME seconds as a one-way step (a TILE_HARPOON_STEP in the empty cell in front of the wall: he jumps
 * up through it and stands on it), at most HARPOON_MAX_STEPS at once: a fourth lets the oldest go. When its time is up the cell is empty again. No SDL.
 */
#ifndef BERNIE_HARPOON_STEPS_H
#define BERNIE_HARPOON_STEPS_H

#include <stdbool.h>

#include "core/tuning.h"
#include "world/tilemap.h"

enum {
    HARPOON_STEP_EVENT_PLACED = 1,      /* a step was made this tick */
    HARPOON_STEP_EVENT_GONE = 2         /* a step let go this tick (its time, or pushed out by a newer one) */
};

typedef struct HarpoonStep {
    bool active;
    int col;
    int row;
    int dir;            /* the way the harpoon points: into the wall, -1 or +1 */
    float age;          /* seconds since it bit */
} HarpoonStep;

typedef struct HarpoonSteps {
    HarpoonStep items[HARPOON_MAX_STEPS];
    int events;         /* HARPOON_STEP_EVENT_* of the last update */
} HarpoonSteps;

/* Makes a step in the empty cell (col, row), the harpoon pointing `dir`; the oldest goes if all are in use. False (nothing changes) when the cell is not empty. */
bool harpoon_steps_add(HarpoonSteps *steps, TileMap *map, int col, int row, int dir);

/* Ages every step; one whose time is up leaves its cell empty. Clears `events` first. */
void harpoon_steps_update(HarpoonSteps *steps, TileMap *map);

/* Is it in the last HARPOON_STEP_WARN seconds (it flickers)? */
bool harpoon_step_fading(const HarpoonStep *step);

#endif /* BERNIE_HARPOON_STEPS_H */
