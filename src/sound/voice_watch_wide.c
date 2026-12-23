/*
 * voice_watch_wide.[ch] - SOUND_WATCH_WIDE: the charged pulse: a deep stroke under a wider, longer sag of time
 */
#include "sound/voice_watch_wide.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

/* A music box tooth plucked at `at` seconds. */
static float tine(float t, float at, float f)
{
    const float u = t - at;
    if (u < 0.0f) {
        return 0.0f;
    }
    return (sinf(TAU * f * u) * 0.32f + sinf(TAU * f * 3.99f * u) * 0.09f * expf(-u / 0.05f)) * expf(-u / 0.28f) * fade_in(u, 0.002f);
}
/* A dry tap at `at` seconds: a wooden or brass click of pitch `f`. */
static float tap(Chip *chip, float t, float at, float f)
{
    const float u = t - at;
    if (u < 0.0f) {
        return 0.0f;
    }
    return (noise(chip, 0, 7000.0f) * 0.3f + sinf(TAU * f * u) * 0.45f) * expf(-u / 0.012f) * fade_in(u, 0.001f);
}

float voice_watch_wide(Chip *chip, float t)
{
    const float deep = (sinf(TAU * (196.0f * t - 45.0f * t * t)) * 0.3f + sinf(TAU * (294.0f * t - 70.0f * t * t)) * 0.16f) * expf(-t / 0.55f);
    const float high = tine(t, 0.0f, 1568.0f) + tine(t, 0.07f, 1175.0f) + tine(t, 0.16f, 784.0f);
    const float ticks = tap(chip, t, 0.3f, 1600.0f) + tap(chip, t, 0.55f, 1300.0f) * 0.7f + tap(chip, t, 0.9f, 1000.0f) * 0.5f;
    return (deep * fade_in(t, 0.02f) + high * 0.7f + ticks * 0.5f) * fade_out(t, 1.3f);
}
