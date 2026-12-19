/*
 * voice_barrel_enter.[ch] - SOUND_BARREL_ENTER: he dives into a barrel tunnel: a hollow wooden boom and a roll.
 */
#include "sound/voice_barrel_enter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_barrel_enter(Chip *chip, float t)
{
    return sinf(TAU * (150.0f - 60.0f * t) * t) * expf(-t / 0.15f) * 0.7f + noise(chip, 0, 1500.0f) * sinf((TAU / 2.0f) * t / 0.45f) * 0.25f;
}
