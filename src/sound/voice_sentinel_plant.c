/*
 * voice_sentinel_plant.[ch] - SOUND_SENTINEL_PLANT: the sentinel plants its halberd: one deep bell-like chime, long and solemn
 */
#include "sound/voice_sentinel_plant.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sentinel_plant(Chip *chip, float t)
{
    const float deep = (sinf(TAU * 147.0f * t) * 0.34f + sinf(TAU * 294.0f * t) * 0.18f + sinf(TAU * 406.0f * t) * 0.12f + sinf(TAU * 882.0f * t) * 0.07f) * expf(-t / 0.5f);
    const float clack = noise(chip, 0, 2400.0f) * 0.24f * expf(-t / 0.025f);
    return (deep + clack) * fade_out(t, 0.95f);
}
