/*
 * voice_halls_spikes.[ch] - SOUND_HALLS_SPIKES: a crystal spike cluster pricks him: a brittle jab
 */
#include "sound/voice_halls_spikes.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_spikes(Chip *chip, float t)
{
    return noise(chip, 0, 7000.0f) * 0.32f * expf(-t / 0.03f) + sinf(TAU * (1500.0f - 2800.0f * t) * t) * 0.2f * fade_out(t, 0.2f);
}
