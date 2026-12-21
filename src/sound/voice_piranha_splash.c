/*
 * voice_piranha_splash.[ch] - SOUND_PIRANHA_SPLASH: the piranha drops back into the water: a plunge and a round bloop
 */
#include "sound/voice_piranha_splash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_piranha_splash(Chip *chip, float t)
{
    const float plunge = noise(chip, 0, 1900.0f) * 0.3f * expf(-t * 9.0f) * fade_in(t, 0.006f);
    const float bloop = sinf(TAU * (700.0f - 460.0f * t) * t) * 0.2f * expf(-t * 12.0f);
    return plunge + bloop;
}
