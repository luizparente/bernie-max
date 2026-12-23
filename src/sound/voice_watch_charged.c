/*
 * voice_watch_charged.[ch] - SOUND_WATCH_CHARGED: the watch is wound full: two quick ticks and a high ting
 */
#include "sound/voice_watch_charged.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

/* A dry tap at `at` seconds: a wooden or brass click of pitch `f`. */
static float tap(Chip *chip, float t, float at, float f)
{
    const float u = t - at;
    if (u < 0.0f) {
        return 0.0f;
    }
    return (noise(chip, 0, 7000.0f) * 0.3f + sinf(TAU * f * u) * 0.45f) * expf(-u / 0.012f) * fade_in(u, 0.001f);
}

float voice_watch_charged(Chip *chip, float t)
{
    const float u = t - 0.11f;
    const float ting = u > 0.0f ? sinf(TAU * 2794.0f * u) * 0.3f * expf(-u / 0.09f) * fade_in(u, 0.002f) : 0.0f;
    return (tap(chip, t, 0.0f, 2200.0f) + tap(chip, t, 0.055f, 2600.0f) + ting) * fade_out(t, 0.32f);
}
