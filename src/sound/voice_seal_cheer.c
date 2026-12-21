/*
 * voice_seal_cheer.[ch] - SOUND_SEAL_CHEER: a freed pup hops for joy: one small bright bark
 */
#include "sound/voice_seal_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_seal_cheer(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (700.0f - 250.0f * t) * t) * 0.3f * expf(-t * 13.0f) * fade_in(t, 0.004f);
}
