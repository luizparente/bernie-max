/*
 * voice_cog_clack.[ch] - SOUND_COG_CLACK: a wall gear's tooth strikes: a bright metallic 'clack' with a ring.
 */
#include "sound/voice_cog_clack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cog_clack(Chip *chip, float t)
{
    const float strike = noise(chip, 0, 5000.0f) * expf(-t / 0.012f) * 0.6f;
    const float ring = (sinf(TAU * 1850.0f * t) * 0.3f + sinf(TAU * 2790.0f * t) * 0.2f) * expf(-t / 0.05f);
    return (strike + ring + sinf(TAU * 240.0f * t) * expf(-t / 0.03f) * 0.4f) * fade_in(t, 0.002f) * fade_out(t, 0.18f);
}
