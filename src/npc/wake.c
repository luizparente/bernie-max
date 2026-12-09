/*
 * wake.[ch] - When a sleeper wakes.
 */
#include "npc/wake.h"

#include <math.h>

#include "core/config.h"

void waker_roll(Waker *waker, Rng *rng, float max_range, float min_share, int activate_percent, int late_percent,
                int contact_percent)
{
    *waker = (Waker){ 0 };
    waker->range = rng_float(rng, max_range * min_share, max_range);
    waker->awakens = rng_percent(rng, activate_percent);
    const bool late = rng_percent(rng, late_percent);
    const bool contact = rng_percent(rng, contact_percent);
    waker->late_riser = !waker->awakens && late;
    waker->by_contact = waker->late_riser && contact;
}

bool waker_wakes(Waker *waker, float dx, float view_w, bool touching, float late_delay)
{
    if (waker->awakens) {
        return fabsf(dx) <= view_w * waker->range;
    }
    if (waker->by_contact) {
        return touching;
    }
    if (waker->late_riser) {
        /* Nothing counts until he has crossed from one side to the other. */
        const int side = dx < 0.0f ? -1 : (dx > 0.0f ? 1 : 0);
        if (waker->side == 0) {
            waker->side = side;
        } else if (!waker->crossed && side != 0 && side != waker->side) {
            waker->crossed = true;
        }
        if (waker->crossed) {
            waker->late_timer += TICK_DT;
            return waker->late_timer >= late_delay;
        }
    }
    return false;
}
