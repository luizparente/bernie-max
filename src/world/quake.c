/*
 * quake.c - The mine's earthquake clock (see quake.h).
 */
#include "world/quake.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

#define TWO_PI 6.28318530717958647692f

static float smooth(float u)
{
    const float x = clampf(u, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

void quake_init(Quake *quake, float interval)
{
    *quake = (Quake){ .interval = interval > 0.0f ? interval : 0.0f };
}

/* Did the time pass a whole multiple of `period` between `before` and `now`? */
static bool crossed(float before, float now, float period)
{
    return floorf(now / period) != floorf(before / period);
}

void quake_update(Quake *quake, bool calm)
{
    quake->events = 0;
    if (quake->interval <= 0.0f) {
        return;
    }
    quake->clock += TICK_DT;
    if (calm) {
        if (quake->shaking) {
            quake->shaking = false;
            quake->t = 0.0f;
            quake->events = QUAKE_EVENT_END;
        }
        return;
    }
    if (!quake->shaking) {
        if (quake->clock >= quake->interval) {
            quake->shaking = true;
            quake->t = 0.0f;
            quake->clock = 0.0f;
            quake->count++;
            quake->events = QUAKE_EVENT_BEGIN | QUAKE_EVENT_RUMBLE;
        }
        return;
    }
    const float before = quake->t;
    quake->t += TICK_DT;
    if (quake->t >= QUAKE_DURATION) {
        quake->shaking = false;
        quake->t = 0.0f;
        quake->events = QUAKE_EVENT_END;
        return;
    }
    if (crossed(before, quake->t, QUAKE_RUMBLE_GAP)) {
        quake->events |= QUAKE_EVENT_RUMBLE;
    }
    if (quake_strength(quake) >= QUAKE_HOP_MIN_STRENGTH && crossed(before, quake->t, 1.0f / QUAKE_HOP_HZ)) {
        quake->events |= QUAKE_EVENT_HEAVE;
    }
}

float quake_strength(const Quake *quake)
{
    if (!quake->shaking) {
        return 0.0f;
    }
    const float rise = smooth(quake->t / QUAKE_ATTACK_TIME);
    const float fall = 1.0f - smooth((quake->t - (QUAKE_DURATION - QUAKE_RELEASE_TIME)) / QUAKE_RELEASE_TIME);
    return rise * fall;
}

float quake_sway(const Quake *quake)
{
    const float t = quake->t;
    const float heave = 0.55f * sinf(TWO_PI * 2.3f * t + 0.7f) + 0.30f * sinf(TWO_PI * 4.1f * t + 2.1f) + 0.15f * sinf(TWO_PI * 6.9f * t + 4.0f);
    return heave * quake_strength(quake);
}

void quake_shake(const Quake *quake, int *dx, int *dy)
{
    const float t = quake->t;
    const float strength = quake_strength(quake);
    const float across = 0.6f * sinf(TWO_PI * 13.0f * t) + 0.4f * sinf(TWO_PI * 21.0f * t + 1.0f);       /* (all under half the frame rate, so every frame is a different jolt) */
    const float up = 0.6f * sinf(TWO_PI * 17.0f * t + 2.0f) + 0.4f * sinf(TWO_PI * 25.0f * t);
    *dx = (int)lroundf(QUAKE_SHAKE_X_PX * strength * across);
    *dy = (int)lroundf(QUAKE_SHAKE_Y_PX * strength * up);
}
