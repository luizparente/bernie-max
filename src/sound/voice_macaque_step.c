/*
 * voice_macaque_step.[ch] - SOUND_MACAQUE_STEP: a macaque's paw pats the wet rock: a small soft slap.
 */
#include "sound/voice_macaque_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_macaque_step(Chip *chip, float t)
{
    const float pat = noise(chip, 0, 2200.0f) * 0.45f * expf(-t / 0.015f);
    const float thump = sinf(TAU * (190.0f - 600.0f * t) * t) * 0.6f * expf(-t / 0.025f);
    return (pat + thump) * fade_in(t, 0.002f) * fade_out(t, 0.09f);
}
