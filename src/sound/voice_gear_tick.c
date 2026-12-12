/*
 * voice_gear_tick.[ch] - SOUND_GEAR_TICK: a gear platform clicks on one notch: a tiny wooden ratchet 'tck' (mild: it repeats).
 */
#include "sound/voice_gear_tick.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gear_tick(Chip *chip, float t)
{
    return (noise(chip, 0, 3000.0f) * 0.35f + sinf(TAU * 620.0f * t) * 0.4f) * expf(-t / 0.014f) * fade_in(t, 0.001f) * fade_out(t, 0.07f);
}
