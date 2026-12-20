/*
 * ring.h - The iron rings of Reindeer Stables' paddock, and the swing on one.
 *
 * Each ring hangs from the arm of a timber post that stands on the bank beside a gap (nothing floats). The Golden Reins' lasso flies up to a ring ahead of him and hooks it (rings_latch): from then on he is a
 * pendulum on a rope (the rope's length is how far he was from the ring, between RING_ROPE_MIN_PX and MAX): gravity swings him, he can pump the swing by holding the way he is going, and he lets go with Jump
 * (carrying the swing's speed and a hop) or Down (just dropping). `rings_step` is the physics, the rule that moves his body and watches the walls is game_rings.h. No SDL.
 */
#ifndef BERNIE_RING_H
#define BERNIE_RING_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"

/* What happened to the swing in the last tick (bits of RingField.events); 0 at rest. */
enum {
    RING_EVENT_HOOKED = 1,      /* the lasso has caught a ring */
    RING_EVENT_RELEASED = 2     /* he has let go (or been knocked off) */
};

typedef struct Ring {
    Vec2 pos;                   /* the ring's middle */
    float post_x;               /* the middle of the post that holds its arm */
    float post_base_y;          /* where the post stands: the bank's floor */
} Ring;

typedef struct RingField {
    Ring items[MAX_RINGS];
    int count;
    bool latched;               /* he swings on a ring (a zeroed field, outside the stables, swings on none) */
    int hooked;                 /* ...this one */
    float theta;                /* rad from straight down, positive to the right */
    float omega;                /* rad/s, positive swings to the right */
    float length;               /* the rope's length, px */
    float cooldown;             /* seconds before another ring can be hooked */
    uint8_t events;             /* RING_EVENT_* of the last update */
} RingField;

void rings_clear(RingField *field);

/* Hangs a ring at `pos` on a post at `post_x` standing on `post_base_y`. False when the field is full (or `field` is NULL). */
bool rings_add(RingField *field, Vec2 pos, float post_x, float post_base_y);

/* The ring whose middle lies within RING_HIT_RADIUS_PX of `point`, or -1. */
int rings_near(const RingField *field, Vec2 point);

/* The nearest ring ahead of `hand` (toward `dir`) that the lasso can be drawn up to (REINS_RING_REACH_*), or -1. */
int rings_ahead(const RingField *field, Vec2 hand, int dir);

/* Hooks ring `index` from his hands at `hand`, moving at `vel`: the rope is as long as he is from the ring (kept between the limits) and he begins with the speed along its arc. False when no such ring or one is already hooked. */
bool rings_latch(RingField *field, int index, Vec2 hand, Vec2 vel);

bool rings_swinging(const RingField *field);

/* Where his hands are on the rope now (the end of the pendulum). */
Vec2 rings_hands(const RingField *field);

/* The velocity of the end of the rope, px/s. */
Vec2 rings_velocity(const RingField *field);

/* One tick of the pendulum; `dir` is the way he holds (-1, 0, +1). Does nothing when he is not swinging. */
void rings_step(RingField *field, int dir);

/* Lets go. `boost` carries the swing's speed away (the caller reads rings_velocity first); sets the cooldown and the released event. */
void rings_release(RingField *field);

/* Advances the cooldown and clears last tick's events. */
void rings_tick(RingField *field);

#endif /* BERNIE_RING_H */
