/*
 * voice_walrus_slam.[ch] - SOUND_WALRUS_SLAM: the walrus slams both flippers down: a huge thud and the ice splitting
 */
#include "sound/voice_walrus_slam.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_walrus_slam(Chip *chip, float t)
{
    const float thud = (sinf(TAU * 52.0f * t) * 0.5f + noise(chip, 0, 500.0f) * 0.3f) * expf(-t * 12.0f) * fade_in(t, 0.003f);
    const float crack = noise(chip, 1, 5200.0f) * 0.26f * expf(-t * 16.0f);
    return thud + crack;
}
