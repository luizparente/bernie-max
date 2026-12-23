/*
 * voice_gear_free.[ch] - SOUND_GEAR_FREE: the jammed gear snaps free: a crack of metal and the whole works whirring up
 */
#include "sound/voice_gear_free.h"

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

float voice_gear_free(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 6000.0f) * 0.34f * expf(-t / 0.05f) + sinf(TAU * 120.0f * t) * 0.34f * expf(-t / 0.1f);
    float ticks = 0.0f;
    float at = 0.16f;
    for (int i = 0; i < 14; i++) {
        ticks += tap(chip, t, at, 700.0f + 90.0f * (float)i);
        at += 0.16f * powf(0.86f, (float)i);
    }
    const float whirr = saw(chip, 0, 40.0f + 90.0f * t) * 0.09f * fade_in(t, 0.9f);
    return (crack + ticks * 0.7f + whirr) * fade_in(t, 0.002f) * fade_out(t, 1.4f);
}
