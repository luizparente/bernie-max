/*
 * voice_cannonball_burst.[ch] - SOUND_CANNONBALL_BURST: a cannonball lands: a heavy thud, splintering planks and a spray of ice
 */
#include "sound/voice_cannonball_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannonball_burst(Chip *chip, float t)
{
    const float thud = sinf(TAU * (90.0f - 40.0f * minf(t, 0.12f) / 0.12f * 0.5f) * t) * expf(-t / 0.1f);
    const float spray = noise(chip, 0, 6000.0f) * 0.45f * expf(-t / 0.12f);
    const float chips = t > 0.06f ? noise(chip, 1, 3500.0f) * 0.3f * expf(-(t - 0.06f) / 0.07f) : 0.0f;
    return thud * 0.9f + spray + chips;
}
