/*
 * voice_wanderer_groan.[ch] - SOUND_WANDERER_GROAN: a Bone Wanderer sees him: a hollow groan through a loose jaw
 */
#include "sound/voice_wanderer_groan.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wanderer_groan(Chip *chip, float t)
{
    const float f = 150.0f - 38.0f * t;
    const float vibrato = 1.0f + 0.04f * sinf(TAU * 6.0f * t);
    const float voice = sinf(TAU * f * vibrato * t) * 0.45f + sinf(TAU * f * 2.0f * t) * 0.22f + sinf(TAU * f * 3.0f * t) * 0.1f;
    return (voice + noise(chip, 0, 1800.0f) * 0.12f) * fade_in(t, 0.12f) * fade_out(t, 0.75f);
}
