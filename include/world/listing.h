/*
 * listing.[ch] - The wreck's list: the galleon lies over to the left, so everything on its decks slides that way.
 *
 * The floor stays level (the generator, the physics and every jump keep the numbers they have): the list is a steady push to the LEFT on whatever stands in a zone of the ship, a
 * target-velocity offset exactly like the wind's (player.wind_push), so that going right means working uphill (he makes 100 - LIST_PUSH_PX), standing still on the glazed planks
 * means drifting down, and the slick floor carries his speed farther than dry wood does. Now and then the ice cracks and the ship SHIFTS: the hull groans for LIST_CREAK_TIME (the
 * warning), and the list steepens by LIST_SHIFT_FACTOR for a short stretch, easing in and out. Which shift comes when is a hash of its number and the level's seed: never the same
 * twice, and a pure function of the seconds since the level began. Everything that feels the list asks `listing_push_at`: him, Claire, the barrels, the crabs, the cannonballs.
 * `listing_tilt` says how steep it is now for the painters and the effects. No SDL.
 */
#ifndef BERNIE_LISTING_H
#define BERNIE_LISTING_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"

typedef struct ListingZone {
    int first_col;
    int last_col;
} ListingZone;

enum {
    LISTING_EVENT_CREAK = 1,    /* the groan before a shift has just begun: the sound of it */
    LISTING_EVENT_SHIFT = 2     /* the shift itself has just begun */
};

typedef struct Listing {
    uint32_t seed;              /* which shift comes when */
    float time;                 /* seconds since the level began */
    ListingZone zones[MAX_LISTING_ZONES];
    int zone_count;
    uint8_t events;             /* of the last tick (listing_update clears them) */
} Listing;

void listing_init(Listing *listing, uint32_t seed);

/* A zone of the ship from `first_col` to `last_col` (inclusive) where it lists. False when full or the span is empty. */
bool listing_add_zone(Listing *listing, int first_col, int last_col);

/* One tick. */
void listing_update(Listing *listing);

/* 1 at rest, up to LIST_SHIFT_FACTOR at the peak of a shift: how steep the list is now. */
float listing_steepness(const Listing *listing);

/* 0 .. 1: the groan: it rises before the shift does (LIST_CREAK_TIME) and stays through the peak (for the painters and the effects). */
float listing_warning(const Listing *listing);

/* The push, px/s, at world x: negative (leftward) inside a zone, 0 outside. */
float listing_push_at(const Listing *listing, float x);

/* True when world x is inside a zone. */
bool listing_in_zone(const Listing *listing, float x);

#endif /* BERNIE_LISTING_H */
