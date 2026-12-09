/*
 * wake.[ch] - When a sleeper wakes: the rules the snowmen set, for whatever else sleeps by the same ones (the bats).
 *
 * Rolled once, when the sleeper is made, and never changed: how near he must come (its own distance, between
 * `min_share` of `max_range` and all of it, in shares of the screen's width), whether it wakes at all when he does
 * (`activate_percent`), and if not, whether it is a late riser (`late_percent`) of the kind that wakes when he touches it
 * (`contact_percent`) or the kind that wakes `late_delay` seconds after he has crossed its x position. The draws are made
 * in the order the snowmen make them. No SDL.
 */
#ifndef BERNIE_WAKE_H
#define BERNIE_WAKE_H

#include <stdbool.h>

#include "core/rng.h"

typedef struct Waker {
    float range;        /* how near he must come to wake it: share of the screen width */
    bool awakens;       /* whether it wakes when he comes near */
    bool late_riser;    /* a sleeper that wakes anyway, one of two ways: */
    bool by_contact;    /* ...when he touches it (no timer), or else a timer after he has passed it */
    int side;           /* the timed riser's count: which side of it he was on... */
    bool crossed;       /* ...whether he has crossed to the other... */
    float late_timer;   /* ...and how long ago */
} Waker;

/* Rolls a waker's fixed traits from `rng`. */
void waker_roll(Waker *waker, Rng *rng, float max_range, float min_share, int activate_percent, int late_percent,
                int contact_percent);

/*
 * One tick of waiting: `dx` is where he is from it (+ to its right), `view_w` the screen's width, `touching` whether his
 * box overlaps it, `late_delay` the timed riser's seconds. True when it should wake now.
 */
bool waker_wakes(Waker *waker, float dx, float view_w, bool touching, float late_delay);

#endif /* BERNIE_WAKE_H */
