/*
 * parrot.h - The Spectral Parrots of the Icebound Wreck.
 *
 * A tattered ghost of a parrot in a faint green glow, with a torn pirate's bandana and a small eye patch, perched on the yardarms, the rails and the lanterns of the wreck. When he
 * comes within PARROT_NOTICE_PX (and is not far above it) it turns its head to him and SQUAWKS for PARROT_SQUAWK_TIME (the warning: the glow pulses, the beak is wide open), then DIVES
 * on a swooping arc to where he stood when the squawk ended (PARROT_DIVE_TIME), and flaps back up the same way to its perch (PARROT_RETURN_TIME); it rests PARROT_REST_TIME before it
 * will notice him again. Touching it in the dive or the climb shoves him like a penguin does (game_parrots.h); every blow FLINGS it (fling.h) and it does not come back. The Icy Sword freezes it
 * where it hangs. A ghost flies through everything but him: its flight is a script of curves of the phase's progress, not physics. Its glow is the one supernatural accent of the stage.
 *
 * `parrot_pose` says how it looks now (the wing's beat, the squawk, the lean of the dive): the painter and the effects draw from that one answer. No SDL.
 */
#ifndef BERNIE_PARROT_H
#define BERNIE_PARROT_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum ParrotState {
    PARROT_PERCHED,         /* on its perch: a head bob, a ruffle */
    PARROT_SQUAWKING,       /* it has seen him: beak wide, glow pulsing */
    PARROT_DIVING,          /* the swoop down at where he was */
    PARROT_RETURNING,       /* flapping back up to the perch */
    PARROT_FLUNG            /* struck: thrown at once, out of the screen */
} ParrotState;

/* What happened in the last tick (bits of Parrot.events), for the effects and the sounds. */
enum {
    PARROT_EVENT_SQUAWK = 1,    /* the squawk has begun */
    PARROT_EVENT_DIVE = 2,      /* it has left the perch */
    PARROT_EVENT_FLAP = 4,      /* a down-stroke of the wings */
    PARROT_EVENT_STRUCK = 8,    /* flung by a blow */
    PARROT_EVENT_FROZEN = 16,   /* the Icy Sword has just frozen it */
    PARROT_EVENT_THAWED = 32,   /* it is let go */
    PARROT_EVENT_PERCH = 64     /* it has settled back on its perch */
};

typedef struct Parrot {
    bool active;
    ParrotState state;
    Body body;              /* its box (its middle is the creature's middle): the flight sets it; a flung one flies on it */
    Vec2 perch;             /* the middle of the box when it sits on its perch */
    int facing;             /* -1 or +1: the way it looks */
    float timer;            /* seconds in the state (flung: seconds flown) */
    float rest;             /* seconds before it will notice him again */
    float clock;            /* seconds since it was made: the wings' beat and the head bob */
    Vec2 to;                /* where the dive ends: where he was at the squawk's end */
    int beats;              /* whole wing beats so far, to tell a new one */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Parrot;

typedef struct ParrotField {
    FlingScreen screen;     /* what is on screen, so that a flung parrot is not gone until it is out of it (set every tick) */
    Parrot items[MAX_PARROTS];
} ParrotField;

typedef struct ParrotPose {
    float wing;             /* -0.45 wings fully up .. +1 fully down */
    float squawk;           /* 0 .. 1: the beak's opening and the glow's pulse */
    float lean;             /* degrees the body leans (+ nose down) */
    float bob;              /* -1 .. +1: the head bob of a perched one */
    float frozen;           /* 0 not frozen .. 1 just frozen */
    bool perched;
} ParrotPose;

void parrots_clear(ParrotField *parrots);

/* Perches one at `perch` (the middle of its box), looking `facing`. False when the field is full. */
bool parrots_add(ParrotField *parrots, Vec2 perch, Facing facing);

/*
 * Parrots along columns `first_col`..`last_col`: on the top of a one-way plank or a brick with PARROT_AIR_ROWS of open air over it, PARROT_GAP_MIN_COLS to
 * PARROT_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h), from `seed` (a stream of its own). Returns how many.
 */
int parrots_place(ParrotField *parrots, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick, with the middle of his body. */
void parrots_update(ParrotField *parrots, Vec2 target);

Rect parrot_rect(const Parrot *parrot);

/* Flings every parrot whose box overlaps `area`, toward `dir` (-1 or +1); how many. */
int parrots_strike(ParrotField *parrots, Rect area, int dir);

/* Freezes every parrot not already frozen whose box overlaps `area`; how many. */
int parrots_freeze(ParrotField *parrots, Rect area);

/* The parrot in its dive or climb (not frozen) touching `body` (the first), or -1. */
int parrots_touching(const ParrotField *parrots, Rect body);

int parrots_count(const ParrotField *parrots);

ParrotPose parrot_pose(const Parrot *parrot);

#endif /* BERNIE_PARROT_H */
