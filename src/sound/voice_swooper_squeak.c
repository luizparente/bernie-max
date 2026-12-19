/*
 * voice_swooper_squeak.[ch] - SOUND_SWOOPER_SQUEAK: a Gravebat Swooper wakes: a high, nervous squeak with a flutter, the warning of its dive.
 */
#include "sound/voice_swooper_squeak.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swooper_squeak(Chip *chip, float t)
{
    (void)chip;
    const float freq = 3200.0f + 900.0f * sinf(TAU * 38.0f * t);
    return sinf(TAU * freq * t) * fade_in(t, 0.005f) * expf(-t / 0.1f) * 0.7f;
}
