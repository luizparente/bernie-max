/*
 * voice_slide_splat.[ch] - SOUND_SLIDE_SPLAT: a snowball comes down on the slope: a wet little 'splat'
 */
#include "sound/voice_slide_splat.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_splat(Chip *chip, float t)
{
    return noise(chip, 0, 2200.0f) * 0.6f * expf(-t / 0.04f) + sinf(TAU * 210.0f * t) * 0.4f * expf(-t / 0.04f);
}
