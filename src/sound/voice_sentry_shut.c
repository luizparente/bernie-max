/*
 * voice_sentry_shut.[ch] - SOUND_SENTRY_SHUT: the little door shuts behind it: a wooden knock and the latch
 */
#include "sound/voice_sentry_shut.h"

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

float voice_sentry_shut(Chip *chip, float t)
{
    const float knock = sinf(TAU * 170.0f * t) * 0.4f * expf(-t / 0.05f) * fade_in(t, 0.002f);
    return (knock + tap(chip, t, 0.09f, 2500.0f) * 0.7f) * fade_out(t, 0.22f);
}
