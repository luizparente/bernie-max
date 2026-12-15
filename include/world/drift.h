/*
 * drift.[ch] - Deep snow drifts on Blizzard Pass: banks of snow, DRIFT_MIN_COLS..DRIFT_MAX_COLS wide, that slow him to DRIFT_SPEED_PERCENT of his pace while he wades through one
 * (Player.in_drift). They lie on flat ground, drawn as a mound of snow heaped over it (render/draw_drifts.h); nothing else cares. No SDL.
 */
#ifndef BERNIE_DRIFT_H
#define BERNIE_DRIFT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"
#include "world/tilemap.h"

typedef struct Drift {
    bool active;
    int col;                /* first column */
    int cols;
    int row;                /* the ground's surface row it lies on */
    int variant;
} Drift;

typedef struct DriftField {
    Drift items[MAX_DRIFTS];
} DriftField;

void drifts_clear(DriftField *drifts);

bool drifts_add(DriftField *drifts, int col, int cols, int row, int variant);

/* On flat ground, DRIFT_GAP_MIN_COLS..DRIFT_GAP_MAX_COLS apart in columns `first_col`..`last_col`; from `seed`. Returns how many. */
int drifts_place(DriftField *drifts, const TileMap *map, uint32_t seed, int first_col, int last_col);

/* Is the world x inside one? */
bool drifts_at(const DriftField *drifts, float x);

int drifts_count(const DriftField *drifts);

#endif /* BERNIE_DRIFT_H */
