/*
 * voice_brute_hurt.[ch] - SOUND_BRUTE_HURT: a blow staggers the brute: a gruff grunt and the rattle of its chain
 */
#include "sound/voice_brute_hurt.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_brute_hurt(Chip *chip, float t)
{
    const float grunt = (saw(chip, 0, 110.0f - 30.0f * t) * 0.35f + pulse(chip, 1, 165.0f, 0.4f) * 0.2f) * fade_out(t, 0.26f) * fade_in(t, 0.015f);
    return grunt + noise(chip, 0, 4800.0f) * 0.2f * (0.5f + 0.5f * sinf(TAU * 45.0f * t)) * fade_out(t, 0.4f);
}
