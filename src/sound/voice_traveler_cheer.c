/*
 * voice_traveler_cheer.[ch] - SOUND_TRAVELER_CHEER: a freed traveler raises a lantern: two warm rising notes
 */
#include "sound/voice_traveler_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_traveler_cheer(Chip *chip, float t)
{
    (void)chip;
    const float a = sinf(TAU * 523.0f * t) * expf(-t / 0.12f);
    const float b = t > 0.12f ? sinf(TAU * 659.0f * (t - 0.12f)) * expf(-(t - 0.12f) / 0.2f) : 0.0f;
    return (a + b) * 0.35f;
}
