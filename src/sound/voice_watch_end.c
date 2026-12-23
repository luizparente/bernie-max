/*
 * voice_watch_end.[ch] - SOUND_WATCH_END: time runs true again: ticks hurrying back up
 */
#include "sound/voice_watch_end.h"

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

float voice_watch_end(Chip *chip, float t)
{
    const float ticks = tap(chip, t, 0.0f, 1100.0f) * 0.6f + tap(chip, t, 0.15f, 1500.0f) * 0.8f + tap(chip, t, 0.25f, 1900.0f) + tap(chip, t, 0.32f, 2400.0f);
    return ticks * fade_out(t, 0.45f);
}
