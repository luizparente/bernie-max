/*
 * voice_gremlin_hit.[ch] - SOUND_GREMLIN_HIT: a Coal Gremlin is knocked away: a thin squeal that climbs and flies off.
 */
#include "sound/voice_gremlin_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gremlin_hit(Chip *chip, float t)
{
    const float freq = 900.0f + 2400.0f * (1.0f - expf(-12.0f * t));
    return sinf(TAU * freq * t) * fade_in(t, 0.004f) * expf(-t / 0.08f) + noise(chip, 0, 6000.0f) * expf(-t / 0.02f) * 0.25f;
}
