/*
 * voice_golem_slam.[ch] - SOUND_GOLEM_SLAM: the Golem's fists hit the floor: a deep boom and a rattle of stone.
 */
#include "sound/voice_golem_slam.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_golem_slam(Chip *chip, float t)
{
    const float freq = 35.0f + 70.0f * expf(-3.0f * t);
    return sinf(TAU * freq * t) * fade_in(t, 0.004f) * expf(-t / 0.2f) * 0.9f + noise(chip, 0, 2200.0f) * expf(-t / 0.12f) * 0.5f;
}
