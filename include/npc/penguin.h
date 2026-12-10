/*
 * penguin.h - Evil penguins.
 *
 * A penguin waddles about near where it stands and, once Bernie is in sight,
 * comes after him (slower than he runs). Anything that strikes one (see
 * penguins_strike()) throws it out of the screen in a long tumbling arc. It
 * does not die: it lands out of sight, is dazed for a moment, then walks back.
 * But struck again while it is still dazed it is banished: it is sent off the
 * screen in the same arc, ignoring walls, and is gone for good (it is only
 * back if the level is rebuilt).
 *
 * Every penguin has its own random size, within a threshold around Bernie's
 * (PENGUIN_MIN_SCALE .. PENGUIN_MAX_SCALE of his height), so some stand shorter
 * than him and some taller. The size is one of PENGUIN_SIZES steps, which is
 * also what the renderer paints: whole-pixel sprites, never scaled.
 *
 * The level generator scatters them over flat open ground; where they go and
 * how big they are depend only on the level's seed. No SDL in here.
 */
#ifndef BERNIE_PENGUIN_H
#define BERNIE_PENGUIN_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "world/physics.h"
#include "world/tilemap.h"
#include "core/tuning.h"
#include "npc/worm_colour.h"

typedef enum PenguinState {
    PENGUIN_WALKING,      /* patrolling, or chasing Bernie */
    PENGUIN_FLYING,       /* thrown: tumbling through the air, harmless */
    PENGUIN_DAZED         /* landed after a throw: harmless for a moment */
} PenguinState;

/* What kind of walker it is: the behaviour is one (so "penguin" is the generic name of this creature), the looks and the
 * sounds are the species'. The cave has worms where the forest has penguins. */
typedef enum PenguinSpecies {
    SPECIES_PENGUIN,
    SPECIES_WORM
} PenguinSpecies;

enum {
    PENGUIN_EVENT_FROZEN = 1,   /* the Icy Sword has just frozen it */
    PENGUIN_EVENT_THAWED = 2    /* it is let go */
};

typedef struct Penguin {
    bool active;
    PenguinSpecies species;
    WormColour colour;      /* a worm's colour (WORM_GREEN for every other species), rolled once and kept */
    PenguinState state;
    Body body;
    int size;               /* 0 (shortest) .. PENGUIN_SIZES - 1 (tallest) */
    Facing facing;
    bool chasing;           /* it has seen Bernie */
    float timer;            /* flying: seconds in the air; dazed: seconds left */
    float walk_distance;    /* pixels walked, drives the waddle */
    float home_x;           /* the middle of its patrol */
    Vec2 safe;              /* where its feet last stood: where a fall puts it back */
    int thrown_dir;         /* which way it was last thrown (-1 or +1) */
    bool banished;          /* flying for good: it leaves and does not come back */
    bool aimed;             /* a thrown one has chosen where it lands (on its first tick in the air, when the map is at hand) */
    float frozen;           /* seconds of ice left (freeze.h): it stands as a block of ice, harmless, until let go */
    uint8_t events;         /* PENGUIN_EVENT_* of the last tick */
} Penguin;

typedef struct PenguinField {
    Penguin items[MAX_PENGUINS];
    float screen_left;      /* the world span on screen, to throw penguins */
    float screen_right;     /* ...out of it (equal: none is set) */
} PenguinField;

void penguins_clear(PenguinField *penguins);

/*
 * Tells the field which stretch of the world is on screen, [left, right]. A
 * struck penguin is thrown past the edge of it in the direction of the blow
 * (by PENGUIN_THROW_MARGIN, at least PENGUIN_MIN_RANGE), so it is out of sight
 * wherever the camera is, over flat ground. Without a screen it flies
 * PENGUIN_DEFAULT_RANGE.
 */
void penguins_set_screen(PenguinField *penguins, float left, float right);

/* Box sizes for a size step (clamped to 0 .. PENGUIN_SIZES - 1). */
float penguin_height(int size);
float penguin_width(int size);

/*
 * Scatters penguins over `map` between columns `first_col` and `last_col`,
 * from `seed`: flat open ground five tiles wide, PENGUIN_GAP_MIN_COLS to
 * PENGUIN_GAP_MAX_COLS apart (scaled by `gap_percent`: 100 as they are, 200 half as many) at the start of the stretch and ever closer to the end
 * of it (enemy_ramp.h), each a random size. The ground may be snow or the lake's ice. Returns how many were placed.
 */
int penguins_place(PenguinField *penguins, const TileMap *map, uint32_t seed,
                  int first_col, int last_col, int gap_percent);

/* Turns every walker placed so far into a worm (the cave: same places, same sizes, another creature). */
/* Turns every walker into a worm, each with a colour of its own rolled from `seed` and its place in the field. */
void penguins_make_worms(PenguinField *penguins, uint32_t seed);

/*
 * Puts one penguin of size step `size` with its feet at `feet` (bottom
 * middle of its box). Returns its index, or -1 when the field is full.
 */
int penguins_add(PenguinField *penguins, Vec2 feet, int size, Facing facing);

Rect penguin_rect(const Penguin *penguin);

/*
 * Advances every penguin one tick. `target` is Bernie's feet (bottom middle):
 * penguins that see him chase him, the others patrol. Penguins far from him
 * wait where they are, except those in the air.
 */
void penguins_update(PenguinField *penguins, const TileMap *map, Vec2 target);

/*
 * Throws every penguin whose box overlaps `area` (that is not already in the
 * air) out of the screen, toward `dir` (-1 or +1). One that was dazed is
 * banished instead. Returns how many.
 */
int penguins_strike(PenguinField *penguins, Rect area, int dir);

/* Freezes every walker (or worm) in reach of `area` that is on its feet (not flying): it is a block of ice for FREEZE_SECONDS. How many. */
int penguins_freeze(PenguinField *penguins, Rect area);

/* Throws penguin `index` toward `dir` (-1 or +1) if it can be struck now;
 * banishing it if it is dazed. */
bool penguins_throw(PenguinField *penguins, int index, int dir);

/* True when a penguin can be struck now: it is not already flying. */
bool penguin_can_be_struck(const Penguin *penguin);

/*
 * The walking penguin that touches `body` (the closest in x if several), or
 * -1. Flying and dazed ones are harmless, and a hit needs a little overlap
 * (PENGUIN_BODY_INSET), not just a brush.
 */
int penguins_touching(const PenguinField *penguins, Rect body);

int penguins_count(const PenguinField *penguins);

#endif /* BERNIE_PENGUIN_H */
