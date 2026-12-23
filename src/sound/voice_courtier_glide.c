/*
 * voice_courtier_glide.[ch] - SOUND_COURTIER_GLIDE: a courtier glides: a soft swish of silk over polished ice
 */
#include "sound/voice_courtier_glide.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_courtier_glide(Chip *chip, float t)
{
    const float swish = noise(chip, 0, 5200.0f + 2600.0f * t) * 0.3f * fade_in(t, 0.07f) * fade_out(t, 0.22f);
    const float ring = sinf(TAU * 2350.0f * t) * 0.04f * expf(-t / 0.05f);
    return swish + ring;
}
