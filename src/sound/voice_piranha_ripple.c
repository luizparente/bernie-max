/*
 * voice_piranha_ripple.[ch] - SOUND_PIRANHA_RIPPLE: the shadow of an Icefang Piranha crosses under the water: a soft ripple that swells
 */
#include "sound/voice_piranha_ripple.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_piranha_ripple(Chip *chip, float t)
{
    const float ripple = noise(chip, 0, 800.0f + 600.0f * t) * 0.2f * (0.5f + 0.5f * sinf(TAU * 13.0f * t)) * fade_in(t, 0.2f) * fade_out(t, 0.15f);
    const float bloop = sinf(TAU * (300.0f + 500.0f * t) * t) * 0.08f * fade_out(t, 0.4f);
    return ripple + bloop;
}
