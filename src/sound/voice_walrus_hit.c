/*
 * voice_walrus_hit.[ch] - SOUND_WALRUS_HIT: the walrus is struck: a grumpy "uurgh" that falls, and a thud
 */
#include "sound/voice_walrus_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_walrus_hit(Chip *chip, float t)
{
    const float grunt = pulse_at(150.0f - 70.0f * t, t, 0.4f) * 0.24f * expf(-t * 6.0f);
    const float thud = sinf(TAU * 64.0f * t) * 0.3f * expf(-t * 24.0f);
    return grunt + thud + noise(chip, 0, 600.0f) * 0.08f * fade_out(t, 0.4f);
}
