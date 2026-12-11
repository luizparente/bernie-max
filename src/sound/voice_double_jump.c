/*
 * voice_double_jump.[ch] - SOUND_DOUBLE_JUMP: the second jump, in the air (see voice_double_jump.h).
 */
#include "sound/voice_double_jump.h"

#include <math.h>

#include "core/mathutil.h"

#define TWO_PI_F 6.28318530718f

float voice_double_jump(Chip *chip, float t)
{
    const float rise = minf(stepped(t) / 0.13f, 1.0f);
    const float flutter = 1.0f + 0.035f * sinf(TWO_PI_F * 34.0f * t);       /* the spin */
    const float freq = 470.0f * powf(2.0f, 1.9f * rise) * flutter;
    const float lead = pulse(chip, 0, freq, 0.5f);
    const float ring = pulse(chip, 1, freq * 1.5f, 0.125f);
    const float level = fade_in(t, 0.002f) * (t < 0.07f ? 1.0f : fade_out(t - 0.07f, 0.22f));
    return (lead + 0.4f * ring) * level;
}
