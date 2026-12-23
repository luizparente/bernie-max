/*
 * voice_weight_drop.[ch] - SOUND_WEIGHT_DROP: a counterweight is let go: its chain runs rattling over the wheel
 */
#include "sound/voice_weight_drop.h"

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

float voice_weight_drop(Chip *chip, float t)
{
    float sum = 0.0f;
    for (int i = 0; i < 11; i++) {
        sum += tap(chip, t, 0.042f * (float)i, 1700.0f - 95.0f * (float)i);
    }
    return (sum + noise(chip, 1, 1100.0f) * 0.08f) * fade_out(t, 0.5f);
}
