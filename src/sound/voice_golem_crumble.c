/*
 * voice_golem_crumble.[ch] - SOUND_GOLEM_CRUMBLE: the last blow: the Golem is thrown off in a grinding rumble of stone.
 */
#include "sound/voice_golem_crumble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_golem_crumble(Chip *chip, float t)
{
    return noise(chip, 0, 1200.0f) * expf(-t / 0.35f) * (0.6f + 0.4f * sinf(TAU * 23.0f * t)) * 0.7f + sinf(TAU * 52.0f * t) * expf(-t / 0.3f) * 0.4f;
}
