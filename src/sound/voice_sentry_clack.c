/*
 * voice_sentry_clack.[ch] - SOUND_SENTRY_CLACK: its wooden wings clack like castanets
 */
#include "sound/voice_sentry_clack.h"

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

float voice_sentry_clack(Chip *chip, float t)
{
    return (tap(chip, t, 0.0f, 1100.0f) + tap(chip, t, 0.028f, 880.0f)) * fade_out(t, 0.09f);
}
