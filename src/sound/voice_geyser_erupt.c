/*
 * voice_geyser_erupt.[ch] - SOUND_GEYSER_ERUPT: a geyser erupts: a booming rush of water and a long hiss of spray
 */
#include "sound/voice_geyser_erupt.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_geyser_erupt(Chip *chip, float t)
{
    const float boom = sinf(TAU * 60.0f * t) * 0.34f * expf(-t * 9.0f) * fade_in(t, 0.01f);
    const float rush = noise(chip, 0, 3200.0f) * 0.3f * fade_in(t, 0.04f) * fade_out(t, 0.7f);
    const float spray = noise(chip, 1, 8000.0f) * 0.1f * fade_out(t, 0.6f);
    return boom + rush + spray;
}
