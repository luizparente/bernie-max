/*
 * voice_rock_spike.[ch] - SOUND_ROCK_SPIKE: he runs onto volcanic spikes: a gritty stony crunch and a sharp stab.
 */
#include "sound/voice_rock_spike.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_rock_spike(Chip *chip, float t)
{
    const float crunch = noise(chip, 0, 1100.0f) * 0.5f * expf(-t / 0.05f);
    const float stab = pulse(chip, 0, 880.0f - 2000.0f * t, 0.2f) * 0.3f * expf(-t / 0.06f);
    const float stone = sinf(TAU * 140.0f * t) * 0.4f * expf(-t / 0.035f);
    return (crunch + stab + stone) * fade_in(t, 0.001f) * fade_out(t, 0.3f);
}
