/*
 * voice_swooper_hit.[ch] - SOUND_SWOOPER_HIT: a Swooper is knocked out of the air: a squeak that falls away.
 */
#include "sound/voice_swooper_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swooper_hit(Chip *chip, float t)
{
    (void)chip;
    const float freq = 900.0f + 1900.0f * expf(-8.0f * t);
    return sinf(TAU * freq * t) * fade_in(t, 0.004f) * expf(-t / 0.1f) * 0.8f;
}
