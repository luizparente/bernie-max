/*
 * voice_reins_hit.[ch] - SOUND_REINS_HIT: the lasso snaps round a foe: a sharp leather slap and a low thump
 */
#include "sound/voice_reins_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_reins_hit(Chip *chip, float t)
{
    const float slap = noise(chip, 0, 6000.0f) * 0.65f * expf(-t / 0.03f);
    const float thump = sinf(TAU * (150.0f - 60.0f * t) * t) * 0.5f * expf(-t / 0.07f);
    return slap + thump;
}
