/*
 * voice_kite_hit.[ch] - SOUND_KITE_HIT: a kite scout is struck: a rip of cloth and a thin squeal as it is flung away
 */
#include "sound/voice_kite_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_kite_hit(Chip *chip, float t)
{
    const float rip = noise(chip, 0, 2600.0f) * 0.45f * expf(-t / 0.08f);
    const float squeal = sine(chip, 0, 900.0f + 700.0f * t / 0.15f) * 0.3f * expf(-t / 0.12f);
    return rip + squeal;
}
