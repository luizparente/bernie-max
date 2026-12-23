/*
 * voice_monkey_crack.[ch] - SOUND_MONKEY_CRACK: a monkey's bamboo cage cracks: a dry split and a worried little 'oo?'.
 */
#include "sound/voice_monkey_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_monkey_crack(Chip *chip, float t)
{
    const float split = noise(chip, 0, 2400.0f) * 0.5f * expf(-t / 0.03f) + sinf(TAU * 350.0f * t) * 0.3f * expf(-t / 0.05f);
    const float f = 480.0f + 520.0f * (t - 0.12f);
    const float oo = t > 0.12f ? sine(chip, 0, f) * 0.36f * fade_in(t - 0.12f, 0.03f) * fade_out(t - 0.12f, 0.24f) : 0.0f;
    return (split + oo) * fade_in(t, 0.001f) * fade_out(t, 0.36f);
}
