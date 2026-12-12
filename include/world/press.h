/*
 * press.[ch] - The Elf Workshop's stamping presses.
 *
 * A press hangs from the gantry over a stretch of floor: its plate WAITS PRESS_RAISED_ROWS up (he can walk under it), WARNS (shudders and dips a little, PRESS_WARN_TIME),
 * SLAMS down onto the floor and stays there PRESS_SLAM_HOLD, then RISES again. While the plate is low it shoves him from under it. They come in lines of three,
 * PRESS_LINE_SPACING_COLS apart, each PRESS_STAGGER later than the one before, so they slam in sequence along the line. No SDL.
 */
#ifndef BERNIE_PRESS_H
#define BERNIE_PRESS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum PressState {
    PRESS_WAITING,
    PRESS_WARNING,
    PRESS_SLAMMED,
    PRESS_RISING
} PressState;

enum {
    PRESS_EVENT_WARN = 1,       /* the shudder has begun */
    PRESS_EVENT_SLAM = 2,       /* the plate has hit the floor */
    PRESS_EVENT_RISE = 4        /* it begins to rise */
};

typedef struct Press {
    bool active;
    Vec2 base;          /* where the plate lands on the floor: x is its middle */
    float phase;        /* seconds into the cycle */
    uint8_t events;
} Press;

typedef struct PressField {
    Press items[MAX_PRESSES];
} PressField;

void presses_clear(PressField *presses);

/* Puts a press whose plate lands at `base`, `phase` seconds into its cycle. False when full. */
bool presses_add(PressField *presses, Vec2 base, float phase);

/* Lines of three on flat floor with open air for PRESS_RAISED_ROWS + 1 rows over it in columns `first_col`..`last_col`, PRESS_GAP_MIN_COLS to PRESS_GAP_MAX_COLS apart (times `gap_percent`/100); adds to what is there. Returns how many presses. */
int presses_place(PressField *presses, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick. */
void presses_update(PressField *presses);

PressState press_state(const Press *press);

/* The y of the plate's bottom edge now: on the floor (base.y) when slammed, PRESS_RAISED_ROWS rows up when waiting. */
float press_plate_bottom(const Press *press);

Rect press_plate_rect(const Press *press);

/* The press whose plate is low enough to shove him and touches `body`, or -1. */
int presses_touching(const PressField *presses, Rect body);

int presses_count(const PressField *presses);

#endif /* BERNIE_PRESS_H */
