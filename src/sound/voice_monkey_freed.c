/*
 * voice_monkey_freed.[ch] - SOUND_MONKEY_FREED: a baby monkey is free: poles tumbling and a happy 'oo-oo-ee!' climbing.
 */
#include "sound/voice_monkey_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_monkey_freed(Chip *chip, float t)
{
    const float tumble = noise(chip, 0, 1900.0f) * 0.3f * expf(-t / 0.06f);
    const int k = t < 0.2f ? 0 : (t < 0.34f ? 1 : 2);
    const float from = k == 0 ? 0.08f : (k == 1 ? 0.2f : 0.34f);
    const float f = (k == 0 ? 560.0f : (k == 1 ? 640.0f : 920.0f)) + 700.0f * (t - from);
    const float call = t > 0.08f ? (sine(chip, 0, f) * 0.42f + pulse(chip, 1, f * 2.0f, 0.3f) * 0.08f) * fade_in(t - from, 0.015f) * fade_out(t - from, k == 2 ? 0.2f : 0.12f) : 0.0f;
    return (tumble + call) * fade_out(t, 0.55f);
}
