/*
 * voice_catapult_land.[ch] - SOUND_CATAPULT_LAND: a catapulted snowball bursts: a dull thump and a hiss of snow
 */
#include "sound/voice_catapult_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_catapult_land(Chip *chip, float t)
{
    return sinf(TAU * (95.0f - 40.0f * t) * t) * 0.8f * expf(-t / 0.1f) + noise(chip, 0, 1800.0f) * 0.4f * expf(-t / 0.2f);
}
