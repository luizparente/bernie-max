/*
 * trundler.h - The Tin Soldier Trundlers of the Elf Workshop.
 *
 * A wind-up soldier in a red or a blue coat (rolled once, at spawn; the parade on the final belt wears six: level_gauntlet.h) with a tall black hat and a key turning in its back. It marches on the floor and on the conveyor belts
 * about the place it began (TRUNDLER_PATROL_RADIUS_PX) and turns round at a ledge or a wall: it never marches off an edge. A belt carries it too (game_belts.h), so its pace
 * adds to the belt's or takes from it. Touching it as it marches shoves him like a penguin (game_trundlers.h). A somersault that lands on it (player_stomp_rect) throws it
 * off on its back with its key still turning, and gives him a small bounce (TRUNDLER_STOMP_BOUNCE); the fist, the boomerang, the fireball, the Yo-Yo and every other blow
 * FLING it off (fling.h: the penguin's arc, out past the edge of the screen). The Icy Sword freezes it where it stands (freeze.h). A stomped soldier is flung at the same instant (on its back, turning over as it flies): nothing waits before the throw. A flung one is gone for good, but only once it is out of sight.
 *
 * `trundler_pose` says how it looks now (the lean of the march, the ice, the key's turn): the painter and the effects draw from that one answer. No SDL.
 */
#ifndef BERNIE_TRUNDLER_H
#define BERNIE_TRUNDLER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum TrundlerState {
    TRUNDLER_WALKING,      /* the march: harmful to touch */
    TRUNDLER_FLUNG         /* struck or stomped: thrown at once, through everything and out of the screen (stomped, it flies on its back) */
} TrundlerState;

/* What happened in the last tick (bits of Trundler.events), for the effects and the sounds. */
enum {
    TRUNDLER_EVENT_STEP = 1,       /* a clockwork step */
    TRUNDLER_EVENT_STOMPED = 2,    /* tipped over by a stomp */
    TRUNDLER_EVENT_STRUCK = 4,     /* flung by a blow */
    TRUNDLER_EVENT_FROZEN = 8,     /* the Icy Sword has just frozen it */
    TRUNDLER_EVENT_THAWED = 16     /* it is let go */
};

typedef struct Trundler {
    bool active;
    TrundlerState state;
    Body body;
    int facing;             /* -1 or +1 */
    int coat;               /* 0 red, 1 blue (2..5 green, gold, violet, orange in the parade): fixed at spawn */
    bool parade;            /* a soldier of the final belt's parade: its patrol stays where it was put, whatever the belt does */
    float home_x;           /* the middle of its patrol */
    float walk_distance;    /* px walked: the march's phase */
    float next_step;        /* px of walking at which the next step sounds */
    float timer;            /* seconds it has flown (flung) */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Trundler;

typedef struct TrundlerField {
    FlingScreen screen;     /* what is on screen, so that a flung soldier is not gone until it is out of it (set every tick) */
    Trundler items[MAX_TRUNDLERS];
} TrundlerField;

typedef struct TrundlerPose {
    float lean;             /* -1 .. +1: the rock of the march, forward and back */
    float frozen;           /* 0 not frozen .. 1 just frozen */
    float key;              /* turns of the key in its back, 0..1 over one step */
} TrundlerPose;

void trundlers_clear(TrundlerField *trundlers);

/* Puts one standing with its feet at `feet`, its coat rolled from `seed`. False when the field is full. */
bool trundlers_add(TrundlerField *trundlers, Vec2 feet, Facing facing, uint32_t seed);

/*
 * The same for a soldier of the parade on the final belt (level_gauntlet.h), in the coat `coat` (0..TRUNDLER_COATS-1; the soldiers along the level wear only the first
 * TRUNDLER_STREET_COATS). The belt does not drag its patrol along (`parade`): the whole crowd would otherwise march off its end in a heap, and the stretch would be empty when he comes.
 */
bool trundlers_add_parade(TrundlerField *trundlers, Vec2 feet, Facing facing, int coat);

/*
 * Trundlers along the floor in columns `first_col`..`last_col`: on flat floor (or belt) three tiles wide with TRUNDLER_AIR_ROWS of open air over it,
 * TRUNDLER_GAP_MIN_COLS to TRUNDLER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h), from `seed` (a stream of
 * its own). Returns how many.
 */
int trundlers_place(TrundlerField *trundlers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick. */
void trundlers_update(TrundlerField *trundlers, const TileMap *map);

Rect trundler_rect(const Trundler *trundler);

/* Flings every walking trundler whose box overlaps `area`, toward `dir` (-1 or +1); how many. */
int trundlers_strike(TrundlerField *trundlers, Rect area, int dir);

/* Tips over every walking trundler whose box overlaps `area` (the stomp); how many. */
int trundlers_stomp(TrundlerField *trundlers, Rect area);

/* Freezes every walking trundler not already frozen whose box overlaps `area`; how many. */
int trundlers_freeze(TrundlerField *trundlers, Rect area);

/* The walking, unfrozen trundler touching `body` (the first), or -1. */
int trundlers_touching(const TrundlerField *trundlers, Rect body);

int trundlers_count(const TrundlerField *trundlers);

TrundlerPose trundler_pose(const Trundler *trundler);

#endif /* BERNIE_TRUNDLER_H */
