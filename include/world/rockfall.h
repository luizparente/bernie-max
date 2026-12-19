/*
 * rockfall.[ch] - Abandoned Mine's falling rock: stalactite clusters, cave-ins and boulders.
 *
 *  - STALACTITES hang from the roof (a short fang of rock). STALACTITE_DROP_PERCENT of them (rolled once, at spawn) fall when he passes within STALACTITE_TRIGGER_PX of one: it creaks and sheds dust for
 *    STALACTITE_SHAKE_TIME, drops and shatters where it lands. One that hangs or falls shoves him like a thorn.
 *  - CAVE-IN ZONES are stretches of the tunnel (marked in the roof by cracks and dust) that act when he is in them: first pebbles patter down for CAVEIN_PEBBLE_TIME (harmless: dust and a creak, the
 *    warning), then a larger rock falls every CAVEIN_ROCK_GAP seconds on a rhythm, each announced by dust over its column CAVEIN_ROCK_WARN before it comes. A rock that lands on him shoves him. He is never
 *    cornered: a zone is no wider than CAVEIN_ZONE_MAX_COLS and the rhythm leaves him time to cross.
 *  - BOULDERS are let go at the top of the cavern's ramp every BOULDER_GAP seconds while he is within BOULDER_TRIGGER_PX of it, and roll down it at BOULDER_SPEED_PX; touching one shoves him.
 * A rock that lands BLOWS UP IN PIECES (the user, 2026-12-18: render/draw_rockfall flies the shards, presentation/fx_rockfall kicks up the dust). None is struck by a blow (a rock is not alive). Their randomness is a stream of their own. No SDL.
 */
#ifndef BERNIE_ROCKFALL_H
#define BERNIE_ROCKFALL_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum RockKind {
    ROCK_STALACTITE,
    ROCK_PEBBLE,
    ROCK_FALLING,           /* a cave-in's larger rock */
    ROCK_BOULDER
} RockKind;

typedef enum RockState {
    ROCK_HANGING,           /* a stalactite on the roof */
    ROCK_WARNING,           /* dust over its column: it is about to fall (a stalactite: SHAKING) */
    ROCK_DROPPING,
    ROCK_ROLLING,
    ROCK_BROKEN             /* it hit the ground and burst: it reports the burst for a tick, then lies in pieces (`timer` = seconds since, the painter flies them; harmless) for ROCK_SHATTER_TIME, then is inactive (a pebble: at once) */
} RockState;

enum {
    ROCK_EVENT_CREAK = 1,   /* timber and rock complain: a stalactite begins to shake, a zone wakes */
    ROCK_EVENT_DROP = 2,    /* it lets go */
    ROCK_EVENT_LAND = 4,    /* it hits the floor and breaks */
    ROCK_EVENT_PATTER = 8,  /* a pebble falls */
    ROCK_EVENT_ROLL = 16    /* a boulder is let go */
};

typedef struct Rock {
    bool active;
    RockKind kind;
    RockState state;
    Body body;
    float timer;
    bool drops;             /* a stalactite: it will fall when he passes */
    int variant;
    uint8_t events;
} Rock;

typedef struct CaveInZone {
    bool active;            /* this stretch exists */
    int first_col;
    int last_col;
    float timer;            /* seconds since he came in; < 0 while he is out */
    float next_pebble;
    float next_rock;
    bool woke;
} CaveInZone;

typedef struct BoulderRamp {
    bool active;
    float top_x;            /* where a boulder is let go: the top of the ramp (world px) */
    float top_y;            /* the floor there */
    float timer;
} BoulderRamp;

typedef struct RockfallField {
    Rng rng;
    Rock items[MAX_ROCKS];
    CaveInZone zones[MAX_CAVEIN_ZONES];
    BoulderRamp ramp;
    uint8_t events;         /* of the zones and the ramp: ROCK_EVENT_* of the last tick (for the sounds) */
    float event_x;
} RockfallField;

void rockfall_clear(RockfallField *field, uint32_t seed);

/* Hangs a stalactite from the roof at world x (its top at `roof_y`). False when full. */
bool rockfall_add_stalactite(RockfallField *field, float x, float roof_y, bool drops, int variant);

/* A cave-in zone over columns `first_col`..`last_col`. False when there are no more slots. */
bool rockfall_add_zone(RockfallField *field, int first_col, int last_col);

/* The cavern's ramp: boulders are let go at (x, y). */
void rockfall_set_ramp(RockfallField *field, float x, float y);

/* Stalactites along the roof in columns `first_col`..`last_col` (solid roof over open air), STALACTITE_GAP_MIN..MAX apart; returns how many. */
int rockfall_place_stalactites(RockfallField *field, const TileMap *map, uint32_t seed, int first_col, int last_col);

/* One tick with his middle (world px); `target_ok` false while he is down. */
void rockfall_update(RockfallField *field, const TileMap *map, Vec2 target, bool target_ok);

Rect rock_rect(const Rock *rock);

/* The first rock that can hurt (hanging stalactite, dropping, rolling) touching `body`, or -1. */
int rockfall_touching(const RockfallField *field, Rect body);

int rockfall_count(const RockfallField *field);

#endif /* BERNIE_ROCKFALL_H */
