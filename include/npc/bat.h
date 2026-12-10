/*
 * bat.h - The evil bats that hang from the roof of the cave.
 *
 * A bat sleeps folded up in the roof, head down, with only its ears showing below the rock, until it wakes by the snowmen's rules (wake.h). Awake it never rests: it drops
 * off the roof, flutters in a loop, dives at where he stands along a curve, sweeps past, flaps back up, circles, and
 * dives again. Touching it shoves him like a penguin does (game_bats.h); a blow from his fist, the boomerang or a
 * fireball knocks it out of the screen, and it does not come back (a struck penguin does; the roof is a long way up).
 * Its flight is a script (curves of the phase's progress), not physics: it flies through everything but him.
 *
 * `bat_pose` says how it looks now (the wing angle, the tilt, the glow of its eyes): the painter and the effects both
 * draw from that one answer. No SDL.
 */
#ifndef BERNIE_BAT_H
#define BERNIE_BAT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "npc/wake.h"

typedef enum BatPhase {
    BAT_ASLEEP,         /* in the roof, head down, wings wrapped round it, swaying a hair: only its ears show */
    BAT_WAKE,           /* the ears flick and the eyes ignite, it pushes out of the roof, turns over, unwraps and drops */
    BAT_FLUTTER,        /* a loop in the air */
    BAT_DIVE,           /* the curved swoop at him, and out the far side */
    BAT_CLIMB,          /* flapping back up */
    BAT_CIRCLE,         /* circling high, before the next dive */
    BAT_STRUCK          /* knocked out of the screen */
} BatPhase;

/* What happened in the last tick (bits of Bat.events), for the effects and the sounds. */
enum {
    BAT_EVENT_WAKE = 1,     /* the eyes ignite */
    BAT_EVENT_DIVE = 2,     /* a dive begins: a screech */
    BAT_EVENT_FLAP = 4,     /* a down-stroke of the wings */
    BAT_EVENT_STRUCK = 8,   /* it has just been hit */
    BAT_EVENT_FROZEN = 16,  /* the Icy Sword has just frozen it */
    BAT_EVENT_THAWED = 32   /* it is let go */
};

typedef struct Bat {
    bool active;
    Vec2 perch;             /* where it hangs: x is its middle, y the roof it hangs from */
    Vec2 pos;               /* its middle now */
    int facing;             /* -1 or +1: the way it looks */
    Waker waker;            /* rolled when it is made, never changed */
    BatPhase phase;
    float time;             /* seconds into the phase */
    float clock;            /* seconds since it was made: the wings' beat and the sway */
    float eyes;             /* 0 .. 1, the glow */
    Vec2 from, via, to;     /* the curve of the dive or the climb */
    Vec2 centre;            /* where a loop or a circle is about */
    Vec2 vel;               /* struck: how it is flying off */
    float spin;             /* struck: degrees turned so far */
    int beats;              /* whole wing beats so far, to tell a new one */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
    Rng rng;
} Bat;

typedef struct BatField {
    Bat items[MAX_BATS];
} BatField;

/* Roosting it is turned right over, head down: its tilt is half a turn. */
#define BAT_HANG_TILT 180.0f

typedef struct BatPose {
    float wing;             /* the wings' angle: -1 folded up... +1 fully down; 0 level */
    float tilt;             /* degrees the body leans (+ nose down) */
    float eyes;             /* 0 .. 1 */
    bool hanging;           /* upside down on the roof (asleep, or still waking) */
    bool folded;            /* the wings wrapped round the body */
    float ear;              /* 1 while an ear flicks (asleep, and shivering in the roof), else 0 */
} BatPose;

void bats_clear(BatField *bats);

/* Hangs one from the roof at `perch`, its traits rolled from `seed` (and its position). False when the field is full. */
bool bats_add(BatField *bats, Vec2 perch, uint32_t seed);

/*
 * Hangs bats from `perch_y` along columns `first_col`..`last_col`, BAT_GAP_MIN_COLS to BAT_GAP_MAX_COLS apart, closing up towards the end (enemy_ramp.h), from
 * `seed` (a stream of its own). Returns how many.
 */
int bats_place(BatField *bats, uint32_t seed, int first_col, int last_col, float perch_y);

/*
 * One tick. `target` is his middle, `target_box` his box, `view_w` the screen's width, [`screen_left`, `screen_right`]
 * the stretch of the world on screen (a bat struck out of it is gone).
 */
void bats_update(BatField *bats, Vec2 target, Rect target_box, float view_w, float screen_left, float screen_right);

Rect bat_rect(const Bat *bat);

/* Knocks out every bat whose box overlaps `area`, toward `dir` (-1 or +1); how many. */
int bats_strike(BatField *bats, Rect area, int dir);

/* Freezes every bat (not already struck or frozen) whose box overlaps `area`: it hangs where it is for FREEZE_SECONDS (freeze.h). How many. */
int bats_freeze(BatField *bats, Rect area);

/* The awake bat touching `body` (the nearest in x), or -1: asleep, waking and struck ones are harmless. */
int bats_touching(const BatField *bats, Rect body);

int bats_count(const BatField *bats);

BatPose bat_pose(const Bat *bat);

#endif /* BERNIE_BAT_H */
