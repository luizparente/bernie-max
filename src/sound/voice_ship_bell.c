/*
 * voice_ship_bell.[ch] - SOUND_SHIP_BELL: a ship's bell rings as he passes: a deep brass bong that rings on for a while
 */
#include "sound/voice_ship_bell.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_ship_bell(Chip *chip, float t)
{
    const float strike = noise(chip, 0, 5500.0f) * 0.3f * expf(-t / 0.012f);
    const float bong = (sinf(TAU * 392.0f * t) * 0.5f + sinf(TAU * 784.0f * t) * 0.3f + sinf(TAU * 1180.0f * t) * 0.15f + sinf(TAU * 1642.0f * t) * 0.08f) * expf(-t / 0.55f);
    return (strike + bong) * (1.0f + 0.08f * sinf(TAU * 5.5f * t));
}
