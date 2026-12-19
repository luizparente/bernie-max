/*
 * voice_swooper_dive.[ch] - SOUND_SWOOPER_DIVE: a Swooper lets go of the roof: a falling rush of air with a dropping whine.
 */
#include "sound/voice_swooper_dive.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swooper_dive(Chip *chip, float t)
{
    return (noise(chip, 0, 4000.0f - 2400.0f * t) * 0.5f + sinf(TAU * (780.0f - 900.0f * t) * t) * 0.2f) * sinf((TAU / 2.0f) * t / 0.5f);
}
