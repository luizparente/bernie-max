/*
 * voice_parrot_hit.[ch] - SOUND_PARROT_HIT: a ghost parrot is struck: a startled ghostly squeak and a puff of cold air
 */
#include "sound/voice_parrot_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_parrot_hit(Chip *chip, float t)
{
    const float squeak = sinf(TAU * (2400.0f - 1600.0f * minf(t, 0.2f) / 0.2f * 0.6f) * t) * 0.35f * expf(-t / 0.12f);
    const float puff = noise(chip, 0, 2000.0f) * 0.35f * expf(-t / 0.1f);
    return squeak + puff + sinf(TAU * 520.0f * t) * 0.15f * expf(-t / 0.2f);
}
