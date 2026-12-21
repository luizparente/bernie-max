/*
 * crow.h - The Horseshoe Crows of Reindeer Stables (the user's brief: "a glossy black crow with a scruffy chest and a cocky stare, perched on rafters and beams. It spots Bernie, ruffles its feathers for 0.5
 * seconds and flaps along the rafter line while carrying an iron horseshoe in its talons. It drops the horseshoe in a falling arc, then circles back to its perch").
 *
 * It PERCHES on a beam, a loft board or a bale stack (head tilting). When he is within CROW_NOTICE_PX sideways and below it within CROW_NOTICE_BELOW_PX, and CROW_COOLDOWN seconds have passed, it RUFFLES for
 * CROW_RUFFLE_TIME (the warning), then FLIES along the line of its perch toward him (CROW_FLY_SPEED, never farther than CROW_RANGE_PX from the perch), and lets the horseshoe go (`Crow.shoe`: it falls with
 * CROW_SHOE_GRAVITY, spinning, harmful on touch, and clangs where it lands) when it is over him within CROW_DROP_ALIGN_PX, or when it has flown CROW_FLIGHT_MAX_TIME; then it RETURNS to its perch with a
 * fresh horseshoe. The crow itself is harmful only to a hand that meets it in flight (touch shoves). One blow of any kind flings it. The Icy Sword freezes it. No SDL.
 */
#ifndef BERNIE_CROW_H
#define BERNIE_CROW_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum CrowState {
    CROW_PERCHED,
    CROW_RUFFLING,          /* the feathers fluff up: the warning */
    CROW_FLYING,            /* along the rafter line, the horseshoe in its talons */
    CROW_RETURNING,         /* back to the perch */
    CROW_FLUNG              /* struck: thrown at once, off the screen */
} CrowState;

enum {
    CROW_EVENT_RUFFLE = 1,      /* the feathers go up (a caw) */
    CROW_EVENT_FLAP = 2,        /* a wingbeat (rate limited) */
    CROW_EVENT_DROP = 4,        /* it lets the horseshoe go */
    CROW_EVENT_CLANG = 8,       /* the horseshoe has landed */
    CROW_EVENT_STRUCK = 16,
    CROW_EVENT_FROZEN = 32,
    CROW_EVENT_THAWED = 64
};

typedef struct Crow {
    bool active;
    CrowState state;
    Body body;              /* only its position and size are used while it flies (no gravity); a flung crow flies on the fling's arc */
    int facing;
    Vec2 perch;             /* where it sits: the middle of its feet */
    float timer;            /* seconds in the state (perched: since it last came back) */
    float flap;             /* seconds flown: the wing's phase */
    float flap_clock;       /* seconds to the next flap sound */
    float frozen;
    bool carrying;          /* it has a horseshoe in its talons */
    bool shoe_active;       /* the horseshoe is falling */
    Vec2 shoe;              /* its middle */
    Vec2 shoe_vel;
    float shoe_spin;        /* radians turned */
    uint8_t events;
} Crow;

typedef struct CrowField {
    FlingScreen screen;
    Crow items[MAX_CROWS];
} CrowField;

typedef struct CrowPose {
    bool perched;
    float tilt;             /* -1..1 the head tilt while perched (a slow look about) */
    float ruffle;           /* 0..1 how fluffed up it is (the warning) */
    float wing;             /* 0 wings up .. 1 wings down (a beat) */
    float lean;             /* degrees nose-down while it flies */
    bool carrying;
    float frozen;
    bool flung;
} CrowPose;

void crows_clear(CrowField *crows);

/* Puts one on a perch whose middle-of-feet is `perch`. False when the field is full. */
bool crows_add(CrowField *crows, Vec2 perch, Facing facing);

/* Perches along the beams, loft boards and bale tops in columns `first_col`..`last_col`: a top at least CROW_PERCH_MIN_ROWS_UP rows over the base floor with CROW_AIR_ROWS of open air over it, CROW_GAP_MIN..MAX
 * apart (times `gap_percent`/100), closing up (enemy_ramp.h). Does not clear. */
int crows_place(CrowField *crows, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last);

/* One tick; `him` is his body. */
void crows_update(CrowField *crows, const TileMap *map, Rect him);

Rect crow_rect(const Crow *crow);
Rect crow_shoe_rect(const Crow *crow);

/* Flings every crow whose box overlaps `area`, toward `dir`; how many. */
int crows_strike(CrowField *crows, Rect area, int dir);

int crows_freeze(CrowField *crows, Rect area);

/* The crow (flying or perched, not flung or frozen) touching `body`, or -1. */
int crows_touching(const CrowField *crows, Rect body);

/* The crow whose falling horseshoe touches `body`, or -1. */
int crows_shoe_touching(const CrowField *crows, Rect body);

int crows_count(const CrowField *crows);

CrowPose crow_pose(const Crow *crow);

#endif /* BERNIE_CROW_H */
