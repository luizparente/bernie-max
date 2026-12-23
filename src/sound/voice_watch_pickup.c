/*
 * voice_watch_pickup.[ch] - SOUND_WATCH_PICKUP: he takes the Chrono Pocket Watch: its lid clicks and the music box inside chimes up
 */
#include "sound/voice_watch_pickup.h"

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

float voice_watch_pickup(Chip *chip, float t)
{
    const float tune = tine(t, 0.08f, 880.0f) + tine(t, 0.18f, 1108.7f) + tine(t, 0.28f, 1318.5f) + tine(t, 0.38f, 1760.0f);
    return (tap(chip, t, 0.0f, 2600.0f) + tune + tap(chip, t, 0.56f, 3100.0f) * 0.4f + tap(chip, t, 0.68f, 2600.0f) * 0.4f) * fade_out(t, 0.8f);
}
