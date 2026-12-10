/*
 * gull.h - The evil seagulls of Glimmer Lake.
 *
 * A gull cruises the bright sky in a lazy patrol round its station. When he comes within GULL_NOTICE_RANGE it takes an interest: it
 * swings in over him with its wings flared and screams (STALK), folds and stoops on his head along a curve (DIVE), jabs its beak at him
 * (PECK) and flaps back up to cruising height (CLIMB), and rests a moment before it notices him again. Touching it in the stoop, the jabs or the
 * climb shoves him like a penguin does (game_gulls.h); a blow from his fist, the boomerang or a fireball knocks it out of the screen, and it does
 * not come back (like a bat: the sky is a long way up). The Icy Sword freezes it where it hangs for FREEZE_SECONDS (freeze.h).
 * Its flight is a script of curves of the phase's progress, not physics: it flies through everything but him.
 *
 * `gull_pose` says how it looks now (the wing angle, the lean, the beak, the scream): the painter and the effects both draw from
 * that one answer. No SDL.
 */
#ifndef BERNIE_GULL_H
#define BERNIE_GULL_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"

typedef enum GullPhase {
    GULL_CRUISE,        /* the patrol: lazy turns in the sky, wings wide, gliding between beats */
    GULL_STALK,         /* it has seen him: in over his head, wings flared, screaming */
    GULL_DIVE,          /* the stoop: wings swept back, beak first, down at him */
    GULL_PECK,          /* jabbing at his head */
    GULL_CLIMB,         /* flapping hard back up */
    GULL_STRUCK         /* knocked out of the screen */
} GullPhase;

/* What happened in the last tick (bits of Gull.events), for the effects and the sounds. */
enum {
    GULL_EVENT_NOTICE = 1,      /* it has seen him: a scream */
    GULL_EVENT_FLAP = 2,        /* a down-stroke of the wings */
    GULL_EVENT_PECK = 4,        /* a jab of the beak */
    GULL_EVENT_STRUCK = 8,      /* it has just been hit */
    GULL_EVENT_FROZEN = 16,     /* the Icy Sword has just frozen it */
    GULL_EVENT_THAWED = 32      /* it is let go */
};

typedef struct Gull {
    bool active;
    Vec2 station;           /* the middle of its patrol */
    Vec2 pos;               /* its middle now */
    int facing;             /* -1 or +1: the way it looks */
    GullPhase phase;
    float time;             /* seconds into the phase */
    float clock;            /* seconds since it was made: the wings' beat */
    float cruise_time;      /* seconds of patrol */
    float rest;             /* seconds before it may notice him again */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    Vec2 from, via, to;     /* the curve of the stoop or the climb */
    Vec2 vel;               /* struck: how it is flying off */
    float spin;             /* struck: degrees turned so far */
    int beats;              /* whole wing beats so far, to tell a new one */
    int jabs;               /* jabs so far in this peck */
    uint8_t events;
    Rng rng;
} Gull;

typedef struct GullField {
    Gull items[MAX_GULLS];
} GullField;

typedef struct GullPose {
    float wing;             /* -1 folded back (the stoop only); else -0.45 wings fully up ... +1 fully down */
    float tilt;             /* degrees the body leans (+ nose down) */
    float beak;             /* 0 shut .. 1 wide open (a scream) */
    float jab;              /* 0 .. 1: the head thrust forward in a peck */
    float frozen;           /* 0 not frozen .. 1 just frozen: the ice over it thins as it thaws */
} GullPose;

void gulls_clear(GullField *gulls);

/* Puts one in the sky with its patrol about `station`, its traits rolled from `seed` (and its position). False when the field is full. */
bool gulls_add(GullField *gulls, Vec2 station, uint32_t seed);

/*
 * Stations along columns `first_col`..`last_col`, GULL_GAP_MIN_COLS to GULL_GAP_MAX_COLS apart, closing up towards the end (enemy_ramp.h), at a cruising
 * height each of its own, from `seed` (a stream of its own). Returns how many.
 */
int gulls_place(GullField *gulls, uint32_t seed, int first_col, int last_col);

/*
 * One tick. `target` is his middle, [`screen_left`, `screen_right`] the stretch of the world on screen (a gull struck
 * out of it is gone).
 */
void gulls_update(GullField *gulls, Vec2 target, float screen_left, float screen_right);

Rect gull_rect(const Gull *gull);

/* Knocks out every gull whose box overlaps `area`, toward `dir` (-1 or +1); how many. */
int gulls_strike(GullField *gulls, Rect area, int dir);

/* Freezes every gull (not already struck or frozen) whose box overlaps `area`; how many. */
int gulls_freeze(GullField *gulls, Rect area);

/* The gull touching `body` that is stooping, jabbing or climbing (the nearest in x), or -1: cruising, stalking, frozen and struck ones are harmless. */
int gulls_touching(const GullField *gulls, Rect body);

int gulls_count(const GullField *gulls);

GullPose gull_pose(const Gull *gull);

#endif /* BERNIE_GULL_H */
