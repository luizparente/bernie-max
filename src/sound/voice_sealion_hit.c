/*
 * voice_sealion_hit.[ch] - SOUND_SEALION_HIT: a sealion struck: an angry, honking grunt.
 */
#include "sound/voice_sealion_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sealion_hit(Chip *chip, float t)
{
    const float freq = 250.0f - 120.0f * fminf(t / 0.3f, 1.0f);
    return (pulse(chip, 0, freq, 0.3f) * 0.6f + saw(chip, 1, freq * 2.01f) * 0.3f) * fade_in(t, 0.01f) * fade_out(t, 0.28f) + noise(chip, 0, 5000.0f) * 0.18f * expf(-t / 0.03f);
}
