/*
 * bell_staff.[ch] - The Winter Staff (see bell_staff.h).
 */
#include "items/bell_staff.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

#define BELL_FRONT_PX 3.0f      /* how thick its leading edge is for the wall test */

void bell_ring_clear(BellRing *ring)
{
    memset(ring, 0, sizeof *ring);
}

bool bell_ring_launch(BellRing *ring, Vec2 origin, int dir, bool charged)
{
    if (ring->cooldown > 0.0f) {
        return false;
    }
    ring->active = true;
    ring->origin = origin;
    ring->dir = dir < 0 ? -1 : 1;
    ring->radius = 0.0f;
    ring->charged = charged;
    ring->range = charged ? BELL_CHARGED_RANGE_PX : BELL_RING_RANGE_PX;
    ring->speed = charged ? BELL_CHARGED_SPEED : BELL_RING_SPEED;
    ring->cooldown = BELL_COOLDOWN;
    ring->events |= BELL_EVENT_RING | (charged ? BELL_EVENT_CHARGED : 0);
    return true;
}

void bell_ring_update(BellRing *ring)
{
    ring->cooldown = maxf(ring->cooldown - TICK_DT, 0.0f);
    if (!ring->active) {
        return;
    }
    ring->radius += ring->speed * TICK_DT;
    if (ring->radius >= ring->range) {
        ring->radius = ring->range;
        ring->active = false;
    }
}

bool bell_ring_striking(const BellRing *ring)
{
    return ring->active;
}

Rect bell_ring_rect(const BellRing *ring)
{
    const float half = maxf(BELL_ARC_MIN_PX, ring->radius * BELL_ARC_RISE);
    const float x = ring->dir > 0 ? ring->origin.x : ring->origin.x - ring->radius;
    return (Rect){ x, ring->origin.y - half, ring->radius, half * 2.0f };
}

void bell_ring_stop(BellRing *ring)
{
    ring->active = false;
    ring->spent = false;
}

void bell_ring_wall_probes(const BellRing *ring, Rect *low, Rect *high)
{
    const float front = ring->origin.x + (float)ring->dir * ring->radius;
    const float x = ring->dir > 0 ? front : front - BELL_FRONT_PX;
    *low = (Rect){ x, ring->origin.y - BELL_BARRIER_HALF_PX, BELL_FRONT_PX, BELL_BARRIER_HALF_PX * 2.0f };
    *high = (Rect){ x, ring->origin.y - BELL_BARRIER_RISE_PX - BELL_BARRIER_HALF_PX, BELL_FRONT_PX, BELL_BARRIER_HALF_PX * 2.0f };
}

float bell_ring_progress(const BellRing *ring)
{
    return ring->range > 0.0f ? clampf(ring->radius / ring->range, 0.0f, 1.0f) : 0.0f;
}
