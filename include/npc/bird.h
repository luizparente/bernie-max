/*
 * bird.h - The evil birds of Aurora Ridge (the user, 2026-12-10: "evil birds of varying sizes and colors... pretty much just flying by, but they
 * attack the biplane if it gets too close").
 *
 * A bird is made once, at the level's making, with a size (a sparrow to an eagle: BIRD_SIZE_MIN..MAX, the hit box, the wing beat and the voice
 * follow it), one of BIRD_PALETTES plumages, a way (towards the plane, with the scene rushing at it, or along with the sky, slowly, to be overtaken)
 * and a pace: all rolled in `birds_add` and fixed for good. Until the screen's right edge reaches its place in the sky it is not there; then it comes
 * in at the right edge and just flies by, bobbing a little on its wings (CRUISE).
 *
 * If the plane comes within BIRD_NOTICE_RANGE and can be hurt it goes for it, once: it slows, flares its wings and screams (WARN, BIRD_WARN_TIME:
 * the plane's chance to get out of the way), then shoots at where the plane is, turning towards it at no more than BIRD_LUNGE_TURN a second
 * (LUNGE), so a plane that has moved away is missed. Then it flies on as if nothing had happened. Any bird that touches the plane knocks it out of
 * the sky (game_birds.h) and is ruffled by it (BUMP). A bird is gone once it is well outside the screen. Its flight is a script and a little
 * steering, not physics: it flies through everything but the plane.
 *
 * `bird_pose` says how it looks now (the wings, the lean, the beak, the glare): the painter and the effects both draw from that one answer. No SDL.
 */
#ifndef BERNIE_BIRD_H
#define BERNIE_BIRD_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"

#define BIRD_PALETTES 8             /* the plumages (the painter owns the colours) */

typedef enum BirdPhase {
    BIRD_CRUISE,        /* just flying by */
    BIRD_WARN,          /* it has seen the plane: hanging there, wings flared, screaming */
    BIRD_LUNGE          /* the strike: shooting at the plane */
} BirdPhase;

/* What happened in the last tick (bits of Bird.events), for the effects and the sounds. */
enum {
    BIRD_EVENT_NOTICE = 1,      /* it has seen the plane: a scream */
    BIRD_EVENT_FLAP = 2,        /* a down-stroke of the wings */
    BIRD_EVENT_LUNGE = 4,       /* the strike begins */
    BIRD_EVENT_BUMP = 8,        /* it has hit the plane */
    BIRD_EVENT_ENTER = 16       /* it has come in at the edge of the screen */
};

typedef struct Bird {
    bool active;
    bool entered;           /* it has come in (before that it is only a place in the sky) */
    bool aggressive;        /* rolled once: the vicious kind, that goes for the plane when it comes close (the others only fly by) */
    bool attacked;          /* it has had its go: it only flies by now */
    Vec2 station;           /* where in the sky it comes in: x the world x the screen's right edge must reach, y its height */
    Vec2 pos;               /* its middle now */
    Vec2 vel;               /* px/s through the sky */
    int dir;                /* -1 flies left (at the plane), +1 right (along with it) */
    int facing;             /* the way it looks */
    float size;             /* rolled once */
    int palette;            /* rolled once: 0 .. BIRD_PALETTES - 1 */
    float speed;            /* rolled once: the pace it flies by at */
    float bob_phase;        /* rolled once: where in its rise and fall it starts */
    BirdPhase phase;
    float time;             /* seconds into the phase */
    float clock;            /* seconds since it came in: the wings' beat */
    float heading;          /* the lunge: radians */
    float ruffled;          /* seconds left of the squawk after it hit the plane */
    int beats;              /* whole wing beats so far, to tell a new one */
    uint8_t events;
    Rng rng;
} Bird;

typedef struct BirdField {
    Bird items[MAX_BIRDS];
} BirdField;

typedef struct BirdPose {
    float flap;             /* -1 wings fully down .. +1 fully up */
    float spread;           /* 0 the wings as they flap .. 1 flared wide and still: the warning */
    float fold;             /* 0 .. 1: the wings swept back along the body, for the strike */
    float tilt;             /* degrees the body leans (+ nose down) */
    float beak;             /* 0 shut .. 1 wide open (a scream) */
    float glare;            /* 0 .. 1: the eyes flare */
} BirdPose;

void birds_clear(BirdField *birds);

/* Puts one in the sky to come in at `station` (x: where the screen's right edge brings it), its traits rolled from `seed` (and its place). False when the field is full. */
bool birds_add(BirdField *birds, Vec2 station, uint32_t seed);

/*
 * Places along columns `first_col`..`last_col`, BIRD_GAP_MIN_COLS to BIRD_GAP_MAX_COLS apart, closing up towards the end (enemy_ramp.h), at a height each
 * of its own and now and then a gang, from `seed` (a stream of its own). Returns how many.
 */
int birds_place(BirdField *birds, uint32_t seed, int first_col, int last_col);

/*
 * One tick. `target` is the plane's middle; `prey` says it can be hurt now (a plane that is thrown, away or blinking is not gone for). [`screen_left`,
 * `screen_right`] is the stretch of the world on screen: birds come in at its right edge and are gone well outside it.
 */
void birds_update(BirdField *birds, Vec2 target, bool prey, float screen_left, float screen_right);

Rect bird_rect(const Bird *bird);

/* The bird (on screen, flying) whose box overlaps `body`, the nearest in x to its middle; or -1. */
int birds_touching(const BirdField *birds, Rect body);

/* It has hit the plane: ruffled, and its strike is over. */
void bird_bump(Bird *bird);

/* Birds not yet gone: the ones still to come in and the ones flying. */
int birds_count(const BirdField *birds);

/* The seconds between two wing beats of this bird's size. */
float bird_flap_seconds(const Bird *bird);

BirdPose bird_pose(const Bird *bird);

#endif /* BERNIE_BIRD_H */
