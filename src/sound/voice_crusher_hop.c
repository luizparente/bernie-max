/*
 * voice_crusher_hop.[ch] - SOUND_CRUSHER_HOP: a Candy Cane Crusher springs off its point: a tight, springy 'boing' with a brittle candy click.
 */
#include "sound/voice_crusher_hop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crusher_hop(Chip *chip, float t)
{
    const float freq = 150.0f + 330.0f * (1.0f - expf(-16.0f * t)) + 12.0f * sinf(TAU * 34.0f * t);
    const float click = noise(chip, 0, (float)SYNTH_RATE / 3.0f) * expf(-t / 0.006f);
    return sinf(TAU * freq * t) * fade_in(t, 0.004f) * expf(-t / 0.11f) + click * 0.35f;
}
