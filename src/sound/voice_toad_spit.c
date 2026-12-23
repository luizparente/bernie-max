/*
 * voice_toad_spit.[ch] - SOUND_TOAD_SPIT: the toad spits: a wet 'ptoo!' and the water whistling up into its arc.
 */
#include "sound/voice_toad_spit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_toad_spit(Chip *chip, float t)
{
    const float pop = sinf(TAU * (520.0f * expf(-20.0f * t) + 90.0f) * t) * 0.6f * expf(-t / 0.05f);
    const float wet = noise(chip, 0, 2600.0f) * 0.34f * expf(-t / 0.04f);
    const float rise = sine(chip, 0, 500.0f + 2200.0f * t) * 0.18f * fade_in(t, 0.08f) * fade_out(t, 0.26f);
    return (pop + wet + rise) * fade_in(t, 0.002f) * fade_out(t, 0.26f);
}
