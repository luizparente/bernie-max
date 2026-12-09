/*
 * voice_worm_burst.[ch] - SOUND_WORM_BURST: dirt crunching apart as a worm bursts from the floor.
 */
#include "sound/voice_worm_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_worm_burst(Chip *chip, float t)
{
    chip->smooth += (0.5f * expf(-t / 0.08f) + 0.05f) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float crunch = chip->smooth * 2.4f * fade_in(t, 0.003f) * expf(-t / 0.13f);
    const float rumble = sinf(TAU * (48.0f + 30.0f * expf(-12.0f * t)) * t) * expf(-t / 0.22f);
    const float hiss = noise(chip, 1, 3500.0f) * 0.25f * fade_in(t, 0.05f) * fade_out(t, 0.45f);
    return 0.8f * crunch + 0.7f * rumble + hiss;
}
