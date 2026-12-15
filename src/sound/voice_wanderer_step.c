/*
 * voice_wanderer_step.[ch] - SOUND_WANDERER_STEP: a Bone Wanderer's shuffle: a dry click of bone on ice, mild because it is frequent
 */
#include "sound/voice_wanderer_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wanderer_step(Chip *chip, float t)
{
    return noise(chip, 0, 6500.0f) * 0.5f * expf(-t / 0.006f) + sinf(TAU * 880.0f * t) * expf(-t / 0.012f) * 0.35f;
}
