/*
 * voice_prism_fire.[ch] - SOUND_PRISM_FIRE: a prism sprite fires: a bright searing zing that falls away
 */
#include "sound/voice_prism_fire.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_prism_fire(Chip *chip, float t)
{
    const float f = 2600.0f - 1500.0f * t;
    const float zing = (saw(chip, 0, f) * 0.16f + sinf(TAU * f * 1.5f * t) * 0.12f) * fade_in(t, 0.008f) * fade_out(t, 0.42f);
    return zing + noise(chip, 0, 11000.0f) * 0.1f * fade_out(t, 0.3f);
}
