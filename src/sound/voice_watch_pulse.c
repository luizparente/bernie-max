/*
 * voice_watch_pulse.[ch] - SOUND_WATCH_PULSE: time stops: a shimmering swell that sags down, its ticks drawing apart
 */
#include "sound/voice_watch_pulse.h"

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

float voice_watch_pulse(Chip *chip, float t)
{
    const float sag = sinf(TAU * (880.0f * t - 380.0f * t * t)) * 0.22f + sinf(TAU * (1320.0f * t - 560.0f * t * t)) * 0.14f;
    const float ticks = tap(chip, t, 0.05f, 2000.0f) + tap(chip, t, 0.17f, 1700.0f) * 0.8f + tap(chip, t, 0.34f, 1400.0f) * 0.6f + tap(chip, t, 0.58f, 1100.0f) * 0.45f;
    return (sag * expf(-t / 0.3f) * fade_in(t, 0.02f) + ticks * 0.6f) * fade_out(t, 0.8f);
}
