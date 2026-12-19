/*
 * voice_gremlin_skitter.[ch] - SOUND_GREMLIN_SKITTER: a Coal Gremlin's scrabbling step: two quick dry claw ticks, mild because it is frequent.
 */
#include "sound/voice_gremlin_skitter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gremlin_skitter(Chip *chip, float t)
{
    const float tick = expf(-fmodf(t, 0.045f) / 0.007f);
    return (noise(chip, 0, 5200.0f) * 0.4f + sinf(TAU * 1500.0f * t) * 0.25f) * tick * expf(-t / 0.09f);
}
