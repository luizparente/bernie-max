/*
 * voice_spike_clink.[ch] - SOUND_SPIKE_CLINK: he runs into rock candy: a sharp glassy 'tikk' with a high chime, nasty but not loud.
 */
#include "sound/voice_spike_clink.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_spike_clink(Chip *chip, float t)
{
    const float tick = noise(chip, 0, (float)SYNTH_RATE / 2.0f) * expf(-t / 0.012f) * 0.6f;
    const float chime = (sinf(TAU * 3100.0f * t) + 0.5f * sinf(TAU * 4700.0f * t)) * expf(-t / 0.08f) * 0.3f;
    return tick + chime;
}
