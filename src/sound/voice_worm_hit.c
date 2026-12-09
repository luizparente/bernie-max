/*
 * voice_worm_hit.[ch] - SOUND_WORM_HIT: a wet "splut" as a worm is struck.
 */
#include "sound/voice_worm_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_worm_hit(Chip *chip, float t)
{
    chip->smooth += 0.25f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float splut = sinf(TAU * (80.0f + 260.0f * expf(-30.0f * t)) * t) * expf(-t / 0.09f);
    const float squelch = chip->smooth * 1.6f * fade_in(t, 0.003f) * expf(-t / 0.07f);
    return 0.9f * splut + 0.7f * squelch;
}
