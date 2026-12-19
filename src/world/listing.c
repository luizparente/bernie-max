/*
 * listing.c - The wreck's list (see listing.h).
 */
#include "world/listing.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define SHIFT_TOTAL (LIST_SHIFT_RISE_TIME + LIST_SHIFT_HOLD_TIME + LIST_SHIFT_FALL_TIME)

void listing_init(Listing *listing, uint32_t seed)
{
    memset(listing, 0, sizeof *listing);
    listing->seed = seed;
}

bool listing_add_zone(Listing *listing, int first_col, int last_col)
{
    if (listing->zone_count >= MAX_LISTING_ZONES || last_col < first_col) {
        return false;
    }
    listing->zones[listing->zone_count++] = (ListingZone){ first_col, last_col };
    return true;
}

/* When shift number `n` begins (the groan comes LIST_CREAK_TIME before it): the period, a hash's jitter either way of it. */
static float shift_start(const Listing *listing, int n)
{
    const float jitter = ((float)(rng_hash(listing->seed ^ (uint32_t)n * 2654435761u) % 1000u) / 1000.0f - 0.5f) * 2.0f * LIST_SHIFT_JITTER;
    return (float)(n + 1) * LIST_SHIFT_PERIOD + jitter;
}

/* The shift (a number) the clock is in or about to be in, or -1 before the first. */
static int shift_near(const Listing *listing, float time)
{
    int n = (int)floorf(time / LIST_SHIFT_PERIOD) - 1;
    for (int k = n; k <= n + 2; k++) {
        if (k >= 0 && time < shift_start(listing, k) + SHIFT_TOTAL && time >= shift_start(listing, k) - LIST_CREAK_TIME) {
            return k;
        }
    }
    return -1;
}

float listing_warning(const Listing *listing)
{
    const int n = shift_near(listing, listing->time);
    if (n < 0) {
        return 0.0f;
    }
    const float into = listing->time - (shift_start(listing, n) - LIST_CREAK_TIME);
    if (into < LIST_CREAK_TIME) {
        return clampf(into / LIST_CREAK_TIME, 0.0f, 1.0f);
    }
    return into < LIST_CREAK_TIME + SHIFT_TOTAL - LIST_SHIFT_FALL_TIME ? 1.0f : clampf(1.0f - (into - (LIST_CREAK_TIME + SHIFT_TOTAL - LIST_SHIFT_FALL_TIME)) / LIST_SHIFT_FALL_TIME, 0.0f, 1.0f);
}

float listing_steepness(const Listing *listing)
{
    const int n = shift_near(listing, listing->time);
    if (n < 0) {
        return 1.0f;
    }
    const float into = listing->time - shift_start(listing, n);
    float level = 0.0f;
    if (into >= 0.0f && into < LIST_SHIFT_RISE_TIME) {
        level = into / LIST_SHIFT_RISE_TIME;
    } else if (into >= LIST_SHIFT_RISE_TIME && into < LIST_SHIFT_RISE_TIME + LIST_SHIFT_HOLD_TIME) {
        level = 1.0f;
    } else if (into >= LIST_SHIFT_RISE_TIME + LIST_SHIFT_HOLD_TIME && into < SHIFT_TOTAL) {
        level = 1.0f - (into - LIST_SHIFT_RISE_TIME - LIST_SHIFT_HOLD_TIME) / LIST_SHIFT_FALL_TIME;
    }
    level = clampf(level, 0.0f, 1.0f);
    return 1.0f + (LIST_SHIFT_FACTOR - 1.0f) * level * level * (3.0f - 2.0f * level);        /* eased */
}

bool listing_in_zone(const Listing *listing, float x)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    for (int i = 0; i < listing->zone_count; i++) {
        if (col >= listing->zones[i].first_col && col <= listing->zones[i].last_col) {
            return true;
        }
    }
    return false;
}

float listing_push_at(const Listing *listing, float x)
{
    return listing_in_zone(listing, x) ? -LIST_PUSH_PX * listing_steepness(listing) : 0.0f;
}

void listing_update(Listing *listing)
{
    listing->events = 0;
    const float before = listing->time;
    listing->time += TICK_DT;
    const int n = shift_near(listing, listing->time);
    if (n >= 0) {
        const float creak = shift_start(listing, n) - LIST_CREAK_TIME;
        const float shift = shift_start(listing, n);
        if (before < creak && listing->time >= creak) {
            listing->events |= LISTING_EVENT_CREAK;
        }
        if (before < shift && listing->time >= shift) {
            listing->events |= LISTING_EVENT_SHIFT;
        }
    }
}
