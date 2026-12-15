/*
 * voice_arrow_stick.[ch] - SOUND_ARROW_STICK: an arrow sticks in the snow: a short hard 'thok'
 */
#include "sound/voice_arrow_stick.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_arrow_stick(Chip *chip, float t)
{
    return sinf(TAU * 190.0f * t) * expf(-t / 0.035f) * 0.7f + noise(chip, 0, 3800.0f) * 0.3f * expf(-t / 0.012f);
}
