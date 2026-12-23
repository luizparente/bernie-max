/*
 * voice_spring_erupt.[ch] - SOUND_SPRING_ERUPT: the geyser goes up: a warm roar of water, a hollow boom under it and the spray pattering back.
 */
#include "sound/voice_spring_erupt.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_spring_erupt(Chip *chip, float t)
{
    chip->smooth += (0.5f * expf(-t / 0.3f) + 0.08f) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float roar = chip->smooth * 1.6f * fade_in(t, 0.02f) * expf(-t / 0.35f);
    const float boom = sinf(TAU * (48.0f + 90.0f * expf(-8.0f * t)) * t) * 0.45f * expf(-t / 0.18f);
    const float patter = noise(chip, 1, 700.0f) * 0.25f * pulse_at(23.0f, t, 0.2f) * fade_in(t, 0.4f) * fade_out(t, 0.9f);
    return (roar + boom + patter) * fade_out(t, 0.9f);
}
