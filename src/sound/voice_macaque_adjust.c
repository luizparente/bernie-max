/*
 * voice_macaque_adjust.[ch] - SOUND_MACAQUE_ADJUST: it sits and pushes its towel back up: a grumbling little 'hrm-hm-hm' and a rustle of cloth.
 */
#include "sound/voice_macaque_adjust.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_macaque_adjust(Chip *chip, float t)
{
    const float syllable = fmodf(t, 0.17f);
    const int k = (int)(t / 0.17f);
    const float f = 300.0f - 34.0f * (float)k + 30.0f * sinf(TAU * 11.0f * t);
    const float grumble = (saw(chip, 0, f) * 0.3f + sine(chip, 1, f * 2.0f) * 0.25f) * fade_in(syllable, 0.012f) * fade_out(syllable, 0.13f);
    const float cloth = noise(chip, 0, 5200.0f) * 0.12f * (0.5f + 0.5f * sinf(TAU * 13.0f * t));
    return (grumble + cloth) * fade_in(t, 0.01f) * fade_out(t, 0.55f);
}
