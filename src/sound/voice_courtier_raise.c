/*
 * voice_courtier_raise.[ch] - SOUND_COURTIER_RAISE: the courtier raises its arm: a thin glassy note sliding up, the warning
 */
#include "sound/voice_courtier_raise.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_courtier_raise(Chip *chip, float t)
{
    const float f = 620.0f + 900.0f * t * 2.0f;
    const float note = (sinf(TAU * f * t * 0.75f) * 0.3f + sinf(TAU * f * 1.51f * t * 0.75f) * 0.12f) * fade_in(t, 0.04f) * fade_out(t, 0.5f);
    return note + noise(chip, 0, 9000.0f) * 0.05f * fade_in(t, 0.4f) * fade_out(t, 0.5f);
}
