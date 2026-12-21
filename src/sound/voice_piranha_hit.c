/*
 * voice_piranha_hit.[ch] - SOUND_PIRANHA_HIT: the piranha is struck: a thin squeal and a snap of teeth
 */
#include "sound/voice_piranha_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_piranha_hit(Chip *chip, float t)
{
    const float squeal = sinf(TAU * (1400.0f - 700.0f * t) * t) * 0.17f * expf(-t * 10.0f);
    const float snap = t > 0.04f ? (noise(chip, 0, 2400.0f) * 0.26f) * expf(-(t - 0.04f) * 60.0f) : 0.0f;
    return squeal + snap;
}
