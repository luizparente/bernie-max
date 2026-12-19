/*
 * voice_spike_rust.[ch] - SOUND_SPIKE_RUST: he is pricked by a rusted spike: a grating scrape and a sharp 'tchk'.
 */
#include "sound/voice_spike_rust.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_spike_rust(Chip *chip, float t)
{
    return noise(chip, 0, 7500.0f) * expf(-t / 0.05f) * 0.5f + sinf(TAU * (1700.0f - 800.0f * t) * t) * expf(-t / 0.08f) * 0.3f;
}
