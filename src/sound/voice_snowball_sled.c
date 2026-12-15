/*
 * voice_snowball_sled.[ch] - SOUND_SNOWBALL_SLED: a snowball is thrown up by a wrecked sled: a hollow wooden bonk and a groaning creak
 */
#include "sound/voice_snowball_sled.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowball_sled(Chip *chip, float t)
{
    const float bonk = sinf(TAU * (260.0f - 140.0f * t) * t) * expf(-t / 0.07f) * 0.7f;
    const float creak = sinf(TAU * (180.0f + 90.0f * t) * t) * 0.18f * fade_out(t, 0.4f) * (0.5f + 0.5f * sinf(TAU * 31.0f * t));
    return bonk + creak + noise(chip, 0, 3000.0f) * 0.15f * expf(-t / 0.02f);
}
