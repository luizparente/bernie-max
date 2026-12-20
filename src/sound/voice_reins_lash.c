/*
 * voice_reins_lash.[ch] - SOUND_REINS_LASH: the lasso is thrown: a leather whip-crack, a quick whistle of rope and a snap at the end
 */
#include "sound/voice_reins_lash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_reins_lash(Chip *chip, float t)
{
    const float whistle = sinf(TAU * (700.0f + 1300.0f * clampf(t / 0.18f, 0.0f, 1.0f)) * t) * 0.18f * sinf(3.14159f * clampf(t / 0.2f, 0.0f, 1.0f));
    const float crack = t > 0.17f ? noise(chip, 0, 7800.0f) * 0.7f * expf(-(t - 0.17f) / 0.025f) : 0.0f;
    return whistle + crack + noise(chip, 1, 2200.0f) * 0.12f * fade_out(t, 0.2f);
}
