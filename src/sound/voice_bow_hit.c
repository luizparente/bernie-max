/*
 * voice_bow_hit.[ch] - SOUND_BOW_HIT: the arrow strikes a creature: a short wooden thwack and a ghostly wail that falls away
 */
#include "sound/voice_bow_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bow_hit(Chip *chip, float t)
{
    const float thwack = noise(chip, 0, 1800.0f) * 0.4f * expf(-t * 40.0f);
    const float wail = sinf(TAU * (720.0f - 520.0f * t) * t) * 0.22f * fade_out(t, 0.4f) * fade_in(t, 0.01f);
    const float low = sinf(TAU * 120.0f * t) * 0.3f * expf(-t * 22.0f);
    return thwack + wail + low;
}
