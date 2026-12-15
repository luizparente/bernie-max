/*
 * voice_icicle_drop.[ch] - SOUND_ICICLE_DROP: an icicle cluster falls: a short falling whistle
 */
#include "sound/voice_icicle_drop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_icicle_drop(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (3400.0f - 3000.0f * t) * t) * 0.5f * fade_in(t, 0.01f) * fade_out(t, 0.35f);
}
