/*
 * voice_cog_tick.[ch] - SOUND_COG_TICK: a Cog Beetle's clockwork ticks as it walks: two tiny clicks (it repeats: mild)
 */
#include "sound/voice_cog_tick.h"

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

float voice_cog_tick(Chip *chip, float t)
{
    return (tap(chip, t, 0.0f, 2900.0f) + tap(chip, t, 0.032f, 2300.0f) * 0.7f) * fade_out(t, 0.07f);
}
