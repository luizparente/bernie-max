/*
 * voice_swooper_perch.[ch] - SOUND_SWOOPER_PERCH: a Swooper catches hold of the roof again: a tiny claw tick and a fold of wings.
 */
#include "sound/voice_swooper_perch.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swooper_perch(Chip *chip, float t)
{
    return sinf(TAU * 2400.0f * t) * expf(-t / 0.01f) * 0.3f + noise(chip, 0, 2200.0f) * expf(-t / 0.04f) * 0.25f;
}
