/*
 * chugger.h - The Choo-Choo Chuggers of the Elf Workshop.
 *
 * A toy locomotive on a short stretch of track (CHUGGER_RAIL_COLS long, on plain floor). It idles, WHISTLES for CHUGGER_WHISTLE_TIME (steam out of the stack: the warning),
 * then CHARGES the whole length of its track at CHUGGER_SPEED and idles again at the far end, then goes back the other way: it never leaves the rail. It leaves a trail of sparks.
 * While it charges, touching any of it shoves him like a penguin does; standing still, only its cowcatcher spikes at the front (CHUGGER_CATCHER_PX) do: a blow on its ROOF or smokestack (the top CHUGGER_ROOF_PX of its box: fist, boomerang, fireball, Yo-Yo or a somersault landing on it) counts,
 * anywhere else only clanks. It is tough: CHUGGER_HITS counted blows, and the first one only stuns it (CHUGGER_STUN_TIME, it sits there derailed and harmless), the last one
 * tips it off its track for good. The Icy Sword freezes it where it stands (freeze.h). The stomp gives him a bounce (CHUGGER_BOUNCE). No SDL.
 */
#ifndef BERNIE_CHUGGER_H
#define BERNIE_CHUGGER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum ChuggerState {
    CHUGGER_IDLE,
    CHUGGER_WHISTLING,
    CHUGGER_CHARGING,
    CHUGGER_STUNNED,
    CHUGGER_DOWN        /* defeated: the whole engine is thrown at once, tipping over as it flies out of the screen (fling.h) */
} ChuggerState;

enum {
    CHUGGER_EVENT_WHISTLE = 1,  /* the whistle has begun */
    CHUGGER_EVENT_CHARGE = 2,   /* it sets off */
    CHUGGER_EVENT_ARRIVE = 4,   /* it has reached the end of the track */
    CHUGGER_EVENT_HIT = 8,      /* a counted blow */
    CHUGGER_EVENT_CLANK = 16,   /* a blow that met the body, not the roof */
    CHUGGER_EVENT_SPARK = 32,   /* a spark flew off a wheel */
    CHUGGER_EVENT_FROZEN = 64,
    CHUGGER_EVENT_THAWED = 128
};

typedef struct Chugger {
    bool active;
    ChuggerState state;
    Body body;
    float rail_left;        /* the leftmost px its box may stand at, and... */
    float rail_right;       /* ...the rightmost */
    int facing;             /* -1 or +1: the way it points; it charges the way it faces */
    int hits_left;
    float idle_for;         /* seconds this idle lasts (rolled when it begins, from its own stream) */
    float timer;            /* (down: the seconds it has flown) */
    float travelled;        /* px charged: the wheels' turn */
    float next_spark;
    float frozen;
    uint32_t rolls;         /* its random stream: advances at every idle */
    uint8_t events;
} Chugger;

typedef struct ChuggerField {
    FlingScreen screen;     /* what is on screen, so that a beaten engine is not gone until it is out of it (set every tick) */
    Chugger items[MAX_CHUGGERS];
} ChuggerField;

typedef struct ChuggerPose {
    float wheels;           /* radians the wheels have turned */
    float puff;             /* 0 .. 1: steam out of the stack (whistling) */
    float shake;            /* -1 .. +1: the rumble of the charge or the stun */
    float frozen;
} ChuggerPose;

void chuggers_clear(ChuggerField *chuggers);

/* Puts one on a track whose left end of the box is at px `rail_left` (the track is CHUGGER_RAIL_COLS wide), standing on `feet_y`, facing `facing`; it starts at the end it faces away from. False when full. */
bool chuggers_add(ChuggerField *chuggers, float rail_left, float feet_y, Facing facing, uint32_t seed);

/* Tracks on plain ground (no belt, one row, CHUGGER_AIR_ROWS of air over it) in columns `first_col`..`last_col`, CHUGGER_GAP_MIN_COLS to CHUGGER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up along the stage; from `seed`. Returns how many. */
int chuggers_place(ChuggerField *chuggers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

void chuggers_update(ChuggerField *chuggers);

Rect chugger_rect(const Chugger *chugger);
Rect chugger_roof_rect(const Chugger *chugger);
Rect chugger_catcher_rect(const Chugger *chugger);

/* A blow over `area`: counted if it reaches a roof (the first stuns, the last tips it off its track), a clank on the body; how many were counted. */
int chuggers_strike(ChuggerField *chuggers, Rect area);

/* Freezes every chugger whose box overlaps `area` and is not already frozen; how many. */
int chuggers_freeze(ChuggerField *chuggers, Rect area);

/* The chugger that harms `body` by touching it, or -1: any part of one that is charging, the cowcatcher's spikes of one that idles or whistles; never a frozen, stunned or fallen one. */
int chuggers_touching(const ChuggerField *chuggers, Rect body);

int chuggers_count(const ChuggerField *chuggers);

ChuggerPose chugger_pose(const Chugger *chugger);

#endif /* BERNIE_CHUGGER_H */
