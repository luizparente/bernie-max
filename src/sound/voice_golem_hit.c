/*
 * voice_golem_hit.[ch] - SOUND_GOLEM_HIT: a blow lands on the glowing weak point: a crack of stone.
 */
#include "sound/voice_golem_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_golem_hit(Chip *chip, float t)
{
    return noise(chip, 0, 3500.0f) * expf(-t / 0.05f) * 0.6f + sinf(TAU * (190.0f - 300.0f * t) * t) * expf(-t / 0.1f) * 0.5f;
}
