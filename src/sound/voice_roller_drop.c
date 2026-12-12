/*
 * voice_roller_drop.[ch] - SOUND_ROLLER_DROP: a toy falls out of a chute: a rattle down the pipe and a small thud on the floor.
 */
#include "sound/voice_roller_drop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_roller_drop(Chip *chip, float t)
{
    const float rattle = noise(chip, 0, 1200.0f) * 0.35f * fade_out(t, 0.3f) * (0.5f + 0.5f * sinf(TAU * 35.0f * t));
    const float thud = t > 0.28f ? sinf(TAU * 120.0f * (t - 0.28f)) * expf(-(t - 0.28f) / 0.04f) * 0.7f : 0.0f;
    return (rattle + thud) * fade_in(t, 0.01f);
}
