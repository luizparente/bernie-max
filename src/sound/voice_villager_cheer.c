/*
 * voice_villager_cheer.[ch] - SOUND_VILLAGER_CHEER: a freed villager hops for joy: a tiny, happy squeak.
 */
#include "sound/voice_villager_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_villager_cheer(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (900.0f + 500.0f * minf(t / 0.08f, 1.0f)) * t) * fade_in(t, 0.004f) * expf(-t / 0.07f);
}
