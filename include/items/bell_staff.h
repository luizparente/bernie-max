/*
 * bell_staff.h - The Winter Staff: Blizzard Pass's item. A tall silver staff topped with a sleigh bell, planted upright in the snow at the end of the Moonlit Approach.
 *
 * In his hand it takes the lantern's place (Shift, Ctrl and Alt ring it, as they cast the lantern, the cannon and the Yo-Yo). A TAP rings the bell: a ring of sound spreads out in
 * front of him (BELL_RING_RANGE_PX at BELL_RING_SPEED) over a wide arc (BELL_ARC_RISE of height each way for every px it has spread), striking every creature it passes like a fist.
 * It does NOT go through things (the user, 2026-12-14): the first wall it meets ends it, and the first creature it strikes ends it (bell_ring_stop; the blow itself stays, only what lies beyond is spared). HOLDING the button for BELL_CHARGE_TIME and letting go rings the CHARGED ring: larger (BELL_CHARGED_RANGE_PX) and slower (BELL_CHARGED_SPEED), a wave of chiming light. Either ring also
 * pushes back the storm: a calm bubble of BELL_CALM_RADIUS_PX round him for BELL_CALM_TIME (BELL_CHARGED_CALM_TIME for the charged one), where the wind does not blow
 * (wind.h). It has no ammo, only a cooldown (BELL_COOLDOWN, 5 s) between rings. A fall puts it back where he fell, and it goes with him to the next stage (carry.h). No SDL.
 */
#ifndef BERNIE_BELL_STAFF_H
#define BERNIE_BELL_STAFF_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"

enum {
    BELL_EVENT_RING = 1,        /* a ring has just been rung */
    BELL_EVENT_CHARGED = 2,     /* ...a charged one (with RING) */
    BELL_EVENT_HIT = 4          /* the ring has struck something this tick */
};

typedef struct BellRing {
    bool active;
    Vec2 origin;            /* where it was rung from (his middle) */
    int dir;                /* -1 or +1: the way he faced */
    float radius;           /* px spread so far */
    float range;            /* px it spreads to before it is spent */
    float speed;            /* px/s */
    bool charged;
    float cooldown;         /* seconds before it may be rung again */
    bool spent;             /* a blow has landed: the ring ends at the start of the next tick, so every creature at the front of it this tick is struck, whatever the order of the rules */
    uint8_t events;
} BellRing;

void bell_ring_clear(BellRing *ring);

/* Rings it from `origin` toward `dir`. False when it is cooling down. */
bool bell_ring_launch(BellRing *ring, Vec2 origin, int dir, bool charged);

/* One tick (the caller clears `events` first: a ring in the same tick sets one). */
void bell_ring_update(BellRing *ring);

/* Is it spreading, and the box it strikes with (the area in front of him that it has covered so far)? */
bool bell_ring_striking(const BellRing *ring);
Rect bell_ring_rect(const BellRing *ring);

/* Ends it now (it struck something, or met a wall). */
void bell_ring_stop(BellRing *ring);

/* The two thin boxes at its leading edge, one at the height of his fist and one BELL_BARRIER_RISE_PX above it: a wall (solid in both) ends the ring; a step of the ground (only the first) does not. */
void bell_ring_wall_probes(const BellRing *ring, Rect *low, Rect *high);

/* How far it has spread, 0 (just rung) .. 1 (spent): for the painter. */
float bell_ring_progress(const BellRing *ring);

#endif /* BERNIE_BELL_STAFF_H */
