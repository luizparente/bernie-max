/*
 * voice_swing_creak.[ch] - SOUND_SWING_CREAK: a lantern platform sways on its chain: a slow squeak of iron.
 */
#include "sound/voice_swing_creak.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swing_creak(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (900.0f + 250.0f * sinf(TAU * 5.0f * t)) * t) * sinf((TAU / 2.0f) * t / 0.4f) * 0.3f;
}
