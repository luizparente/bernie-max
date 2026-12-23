/*
 * voice_toad_hurt.[ch] - SOUND_TOAD_HURT: the first blow only staggers it: a gruff, offended 'gronk'.
 */
#include "sound/voice_toad_hurt.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_toad_hurt(Chip *chip, float t)
{
    const float f = 170.0f - 190.0f * t + 14.0f * sinf(TAU * 33.0f * t);
    const float gronk = pulse(chip, 0, f, 0.42f) * 0.36f + saw(chip, 1, f * 1.5f) * 0.2f;
    const float thud = sinf(TAU * 80.0f * t) * 0.35f * expf(-t / 0.04f);
    return (gronk + thud) * fade_in(t, 0.004f) * fade_out(t, 0.32f);
}
