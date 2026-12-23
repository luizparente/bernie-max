/*
 * voice_teeth_clank.[ch] - SOUND_TEETH_CLANK: the works catch him: a clank of teeth and a jangle
 */
#include "sound/voice_teeth_clank.h"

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

float voice_teeth_clank(Chip *chip, float t)
{
    const float iron = sinf(TAU * 290.0f * t) * 0.3f * expf(-t / 0.08f) + sinf(TAU * 737.0f * t) * 0.18f * expf(-t / 0.05f);
    return (iron + tap(chip, t, 0.0f, 1600.0f) + tap(chip, t, 0.09f, 1250.0f) * 0.7f) * fade_in(t, 0.001f) * fade_out(t, 0.3f);
}
