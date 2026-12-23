/*
 * voice_courtier_spin.[ch] - SOUND_COURTIER_SPIN: the courtier pirouettes: a whirl of skirts, round and round
 */
#include "sound/voice_courtier_spin.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_courtier_spin(Chip *chip, float t)
{
    const float whirl = 0.55f + 0.45f * sinf(TAU * 13.0f * t);
    const float air = noise(chip, 0, 3400.0f + 2400.0f * whirl) * 0.34f * whirl * fade_in(t, 0.03f) * fade_out(t, 0.5f);
    const float tone = sinf(TAU * (420.0f + 110.0f * whirl) * t) * 0.09f * fade_out(t, 0.45f);
    return air + tone;
}
