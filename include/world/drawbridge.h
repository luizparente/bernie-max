/*
 * drawbridge.[ch] - The Snow Fort's drawbridges and the lever boxes that lower them.
 *
 * A moat gap too wide to jump (fort.h FORT_GAP_BRIDGE) is crossed on a frozen drawbridge: the leaf stands raised against the far bank until any blow (fist, boomerang, fireball,
 * item, the shield's dash) strikes the lever box that stands FORT_LEVER_BEFORE_COLS before the gap. The leaf then comes down for FORT_BRIDGE_LOWER_TIME and, once down, its row
 * across the gap is one-way boards (TILE_SHELF) he walks over: it stays down for good. The lever is always on the near bank, so the way is never closed. `events` say what
 * happened this tick (the effects and the sounds read them). No SDL.
 */
#ifndef BERNIE_DRAWBRIDGE_H
#define BERNIE_DRAWBRIDGE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum BridgeState {
    BRIDGE_RAISED,
    BRIDGE_LOWERING,
    BRIDGE_DOWN
} BridgeState;

enum {
    BRIDGE_EVENT_LEVER = 1,     /* the lever was struck */
    BRIDGE_EVENT_LANDED = 2     /* the leaf has come down */
};

typedef struct Drawbridge {
    bool active;
    BridgeState state;
    int first_col;              /* the gap's first column... */
    int cols;                   /* ...its width... */
    int row;                    /* ...and the row of the floor either side (the boards go in it) */
    float timer;                /* seconds since the lever was struck */
    uint8_t events;
} Drawbridge;

typedef struct DrawbridgeField {
    Drawbridge items[MAX_DRAWBRIDGES];
} DrawbridgeField;

void drawbridges_clear(DrawbridgeField *field);

/* Adds a raised one over the gap `cols` wide from `first_col`, its floor at `row`. False when full. */
bool drawbridges_add(DrawbridgeField *field, int first_col, int cols, int row);

/* One tick; lays the boards when a leaf lands. */
void drawbridges_update(DrawbridgeField *field, TileMap *map);

/* Strikes every raised lever `box` touches; how many were thrown. */
int drawbridges_strike(DrawbridgeField *field, Rect box);

/* The lever box: where a blow must land. */
Rect drawbridge_lever_rect(const Drawbridge *bridge);

/* How far the leaf is down: 0 raised .. 1 flat across the gap. */
float drawbridge_lowered(const Drawbridge *bridge);

int drawbridges_count(const DrawbridgeField *field);

/* True when every bridge is down (a test's way of crossing the moats). */
bool drawbridges_all_down(const DrawbridgeField *field);

/* Lowers every bridge at once and lays its boards (the level tests' bot has no fist to strike levers with). */
void drawbridges_lower_all(DrawbridgeField *field, TileMap *map);

#endif /* BERNIE_DRAWBRIDGE_H */
