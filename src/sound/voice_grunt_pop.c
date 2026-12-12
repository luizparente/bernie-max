/*
 * voice_grunt_pop.[ch] - SOUND_GRUNT_POP: a Grunt is knocked away by a blow: a jelly 'pwip' that stretches up and flies off.
 */
#include "sound/voice_grunt_pop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_grunt_pop(Chip *chip, float t)
{
    (void)chip;
    const float freq = 380.0f + 1500.0f * (1.0f - expf(-9.0f * t));
    const float body = sinf(TAU * freq * t) * fade_in(t, 0.004f) * expf(-t / 0.08f);
    const float wob = sinf(TAU * (freq * 0.5f) * t) * expf(-t / 0.05f) * 0.35f;
    return body + wob;
}
