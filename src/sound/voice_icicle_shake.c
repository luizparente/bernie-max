/*
 * voice_icicle_shake.[ch] - SOUND_ICICLE_SHAKE: an icicle cluster trembles before it drops: a thin tinkling of ice
 */
#include "sound/voice_icicle_shake.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_icicle_shake(Chip *chip, float t)
{
    (void)chip;
    const float trill = 0.5f + 0.5f * sinf(TAU * 34.0f * t);
    return (sinf(TAU * 3300.0f * t) * 0.35f + sinf(TAU * 4700.0f * t) * 0.25f + sinf(TAU * 5900.0f * t) * 0.15f) * trill * fade_out(t, 0.4f);
}
