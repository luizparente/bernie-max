/*
 * tank.h - The Sugar Plum Baron's Cannon Tank: the boss of Gingerbread Village.
 *
 * It waits at the far end of the foundry's arena and wakes when he walks in (tank_wake; the door shuts behind him). Its armour shrugs off every blow with a clang:
 * only its CORE, a glowing hatch on its back, can be hurt, and the core is open only while it VENTS after an attack. Three phases of TANK_HITS_PER_PHASE hits each:
 *   1  it lobs a volley of shells (arcs that burst on the street where he stood), then vents;
 *   2  its volleys alternate with a CHARGE (it backs away belching: the warning; then runs at him until it meets the arena's end, and the crash opens the core);
 *   3  a SWEEP of the spinning cannon (a fan of shells, high to low) instead of the volley, the charge as before, and it lobs shells even while it vents.
 * Every blow he has counts on the core (fist, somersault onto it, boomerang, fireball, disc or swirl); each hit closes it and the tank backs off (RECOVERING) before the
 * next attack. When the last hit lands it shakes and blows apart (DYING), then it is WRECKED and `tank_defeated` becomes true: the game then ends the stage as it does at a pole.
 * **It never vanishes** (the user, 2026-12-13: "nothing ever just vanishes here"): the wreck stays where it died, drawn behind Bernie, scorched and still; it hurts nothing, takes no blow
 * and has no body to stop him, so he walks past it, in front of it. The same goes for every boss to come.
 * Touching the tank or a shell or its burst shoves him like a penguin does. The Icy Sword's freeze stops it where it stands (freeze.h). No SDL.
 */
#ifndef BERNIE_TANK_H
#define BERNIE_TANK_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum TankMode {
    TANK_ASLEEP,
    TANK_LOBBING,       /* a volley of lobbed shells */
    TANK_SWEEPING,      /* the spinning cannon's fan (phase 3) */
    TANK_BACKING,       /* the charge's warning */
    TANK_CHARGING,
    TANK_VENTING,       /* the core is open */
    TANK_RECOVERING,    /* hit: the core shut, backing off */
    TANK_DYING,
    TANK_WRECKED        /* blown apart and left where it died: still there, for good */
} TankMode;

/* What happened in the last tick (bits of Tank.events). */
enum {
    TANK_EVENT_WOKE = 1,
    TANK_EVENT_LOB = 2,         /* a shell has left the barrel */
    TANK_EVENT_CHARGE = 4,      /* it starts to run at him */
    TANK_EVENT_CRASH = 8,       /* it met the end of the arena */
    TANK_EVENT_VENT = 16,       /* the core has just opened */
    TANK_EVENT_CLANG = 32,      /* a blow bounced off its armour */
    TANK_EVENT_HIT = 64,        /* a blow struck the core */
    TANK_EVENT_PHASE = 128,     /* it has just gone into the next phase (set with HIT) */
    TANK_EVENT_BOOM = 256,      /* it starts to blow apart */
    TANK_EVENT_WRECKED = 512,   /* the death throes are over: the wreck is left standing */
    TANK_EVENT_FROZEN = 1024,
    TANK_EVENT_THAWED = 2048,
    TANK_EVENT_STEP = 4096      /* its tracks clank (a step of its walk, charge or back-up) */
};

typedef struct TankShell {
    bool active;
    bool bursting;          /* landed: the burst lingers */
    Vec2 pos;               /* its middle */
    Vec2 vel;
    float age;              /* seconds flying, or bursting */
    uint8_t events;         /* TANK_SHELL_EVENT_* of the last tick */
} TankShell;

enum {
    TANK_SHELL_EVENT_BURST = 1  /* it has just landed */
};

typedef struct Tank {
    bool present;           /* the level has one */
    TankMode mode;
    Vec2 pos;               /* top-left corner of its box */
    int facing;             /* -1 or +1: the way its cannon points */
    int hp;
    int round;              /* attacks so far: the pattern of a phase alternates */
    float timer;            /* seconds in the mode */
    float gap;              /* seconds to the next shell */
    int volley_left;        /* shells left in this volley */
    float flash;            /* seconds of the hit flash left */
    float frozen;           /* seconds of ice left; 0 = not frozen */
    float lo, hi;           /* the arena: limits of its middle's x */
    int charge_dir;
    uint32_t events;
    Rng rng;
    TankShell shells[MAX_TANK_SHELLS];
} Tank;

/* The three phases: 1, 2, 3 by hits taken. */
int tank_phase(const Tank *tank);

/* Puts it on the floor of the arena (columns `arena_first`..`cols`-1 of `map`), its middle `from_end_cols` from the world's end. False when there is no floor there. */
bool tank_place(Tank *tank, const TileMap *map, uint32_t seed, int arena_first, int from_end_cols);

/* Wakes it (once; later calls do nothing). */
void tank_wake(Tank *tank);

/* One tick, `target_x` being his middle. */
void tank_update(Tank *tank, const TileMap *map, float target_x);

Rect tank_rect(const Tank *tank);
Rect tank_core_rect(const Tank *tank);
Rect tank_shell_rect(const TankShell *shell);
Rect tank_burst_rect(const TankShell *shell);

/* Is the core open? */
bool tank_exposed(const Tank *tank);

/*
 * A blow over `area`. 2 = it struck the core (a hit), 1 = it met only armour (a clang), 0 = it met nothing or the tank is not awake, or is dying or wrecked. A hit while the core is
 * open closes it. One hit at a time: it flashes TANK_HIT_FLASH and takes no other until it stops.
 */
int tank_strike(Tank *tank, Rect area);

/* The Icy Sword's freeze: false when it is not awake and fighting. */
bool tank_freeze(Tank *tank, Rect area);

/* Does the tank, or one of its shells or bursts, touch `body`? (the first thing that does shoves him; the way to shove is `tank_shove_dir`.) */
bool tank_touching(const Tank *tank, Rect body);
bool tank_shell_touching(const Tank *tank, Rect body);

/* Is it dead for good, its wreck left where it died (the stage is won)? */
bool tank_defeated(const Tank *tank);

int tank_shells_flying(const Tank *tank);

#endif /* BERNIE_TANK_H */
