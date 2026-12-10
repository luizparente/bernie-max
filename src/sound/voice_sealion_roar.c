/*
 * voice_sealion_roar.[ch] - SOUND_SEALION_ROAR: a sealion roars as it wakes: a huge, hoarse bellow that breaks in the middle.
 */
#include "sound/voice_sealion_roar.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sealion_roar(Chip *chip, float t)
{
    const float freq = 120.0f + 70.0f * sinf(3.14159265f * fminf(t / 0.9f, 1.0f)) - 25.0f * t;
    const float growl = 0.5f + 0.5f * sinf(TAU * 38.0f * t);
    const float body = saw(chip, 0, freq) * 0.55f + saw(chip, 1, freq * 1.505f) * 0.3f + pulse(chip, 2, freq * 0.5f, 0.35f) * 0.3f;
    chip->smooth += 0.3f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    return (body * (0.6f + 0.4f * growl) + chip->smooth * 0.9f) * fade_in(t, 0.04f) * fade_out(t, 0.35f);
}
