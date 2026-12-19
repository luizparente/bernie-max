/*
 * voice_golem_step.[ch] - SOUND_GOLEM_STEP: a Stone Golem's plod: a heavy dull thud with a grit of gravel.
 */
#include "sound/voice_golem_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_golem_step(Chip *chip, float t)
{
    return sinf(TAU * 62.0f * t) * expf(-t / 0.07f) * 0.9f + noise(chip, 0, 900.0f) * expf(-t / 0.03f) * 0.4f;
}
