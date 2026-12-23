/*
 * voice_tube_in.[ch] - SOUND_TUBE_IN: the mail tube takes him: a sucking rush of air that climbs, and a thoonk
 */
#include "sound/voice_tube_in.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tube_in(Chip *chip, float t)
{
    const float rush = noise(chip, 0, 900.0f + 7000.0f * t) * 0.26f * fade_in(t, 0.2f) * fade_out(t, 0.42f);
    const float u = t - 0.36f;
    const float thoonk = u > 0.0f ? sinf(TAU * (150.0f * u - 190.0f * u * u)) * 0.5f * expf(-u / 0.06f) : 0.0f;
    return (rush + thoonk) * fade_out(t, 0.55f);
}
