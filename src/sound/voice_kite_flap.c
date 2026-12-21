/*
 * voice_kite_flap.[ch] - SOUND_KITE_FLAP: a kite scout's cloth snaps at the end of a sweep: two quick taut snaps
 */
#include "sound/voice_kite_flap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_kite_flap(Chip *chip, float t)
{
    const float snap = noise(chip, 0, 1900.0f) * 0.55f * expf(-t / 0.04f);
    const float again = t > 0.08f ? noise(chip, 1, 1500.0f) * 0.3f * expf(-(t - 0.08f) / 0.05f) : 0.0f;
    return snap + again + sinf(TAU * 160.0f * t) * 0.15f * expf(-t / 0.06f);
}
