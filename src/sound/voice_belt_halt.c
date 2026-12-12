/*
 * voice_belt_halt.[ch] - SOUND_BELT_HALT: a switching conveyor belt shudders to a stop before it reverses: a grinding, slowing rumble with a dying rattle.
 */
#include "sound/voice_belt_halt.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_belt_halt(Chip *chip, float t)
{
    const float u = t / 0.7f;
    const float grind = saw(chip, 0, 110.0f * (1.0f - 0.65f * u)) * 0.45f;
    const float rattle = noise(chip, 0, 700.0f * (1.0f - 0.7f * u)) * 0.30f * (0.6f + 0.4f * sinf(TAU * 18.0f * (1.0f - 0.6f * u) * t));
    return (grind + rattle) * fade_in(t, 0.02f) * fade_out(t, 0.7f);
}
