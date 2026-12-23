/*
 * voice_cog_hit.[ch] - SOUND_COG_HIT: the beetle is struck: a spring lets go with a sproing and its tin shell clatters
 */
#include "sound/voice_cog_hit.h"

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

float voice_cog_hit(Chip *chip, float t)
{
    const float sproing = sinf(TAU * (340.0f * t + 9.0f * sinf(TAU * 17.0f * t))) * 0.3f * expf(-t / 0.14f);
    const float tin = tap(chip, t, 0.0f, 1200.0f) + tap(chip, t, 0.11f, 1750.0f) * 0.7f + tap(chip, t, 0.2f, 1400.0f) * 0.5f + tap(chip, t, 0.27f, 2100.0f) * 0.35f;
    return (sproing + tin) * fade_in(t, 0.002f) * fade_out(t, 0.45f);
}
