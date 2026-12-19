/*
 * voice_scuttler_burst.[ch] - SOUND_SCUTTLER_BURST: a buried crab bursts out of the floor: a crunching crack of ice and planks and a sharp iron clack
 */
#include "sound/voice_scuttler_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scuttler_burst(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 3200.0f) * 0.5f * expf(-t * 22.0f);
    const float thump = sinf(TAU * (110.0f - 60.0f * t) * t) * 0.4f * expf(-t * 14.0f);
    const float clack = (t > 0.06f ? sinf(TAU * 780.0f * t) * 0.2f * expf(-(t - 0.06f) / 0.06f) : 0.0f);
    return crack + thump + clack;
}
