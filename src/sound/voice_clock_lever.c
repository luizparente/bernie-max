/*
 * voice_clock_lever.[ch] - SOUND_CLOCK_LEVER: a lever box is thrown: a brass clunk and a small bright ping
 */
#include "sound/voice_clock_lever.h"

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

float voice_clock_lever(Chip *chip, float t)
{
    const float ping = sinf(TAU * 1975.0f * (t > 0.09f ? t - 0.09f : 0.0f)) * 0.2f * expf(-t / 0.12f) * (t > 0.09f ? 1.0f : 0.0f);
    return (tap(chip, t, 0.0f, 340.0f) + tap(chip, t, 0.07f, 520.0f) + ping) * fade_out(t, 0.34f);
}
