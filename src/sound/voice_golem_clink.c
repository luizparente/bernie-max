/*
 * voice_golem_clink.[ch] - SOUND_GOLEM_CLINK: a blow rings off the Golem's stone: a hard bright clink that tells him to wait for the glow.
 */
#include "sound/voice_golem_clink.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_golem_clink(Chip *chip, float t)
{
    return (sinf(TAU * 1320.0f * t) * expf(-t / 0.12f) * 0.4f + sinf(TAU * 2110.0f * t) * expf(-t / 0.08f) * 0.3f) + noise(chip, 0, 8000.0f) * expf(-t / 0.006f) * 0.4f;
}
