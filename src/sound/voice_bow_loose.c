/*
 * voice_bow_loose.[ch] - SOUND_BOW_LOOSE: the arrow leaves the string: a low plucked twang that drops, and a thin whistle of air
 */
#include "sound/voice_bow_loose.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bow_loose(Chip *chip, float t)
{
    const float pluck = (sinf(TAU * (190.0f - 70.0f * t) * t) * 0.34f + sinf(TAU * 380.0f * t) * 0.12f) * expf(-t * 14.0f);
    const float air = noise(chip, 0, 4200.0f) * 0.16f * fade_out(t, 0.22f) * fade_in(t, 0.01f);
    const float whistle = sinf(TAU * (1500.0f - 900.0f * t) * t) * 0.07f * fade_out(t, 0.25f);
    return pluck + air + whistle;
}
