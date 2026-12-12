/*
 * voice_tank_hit.[ch] - SOUND_TANK_HIT: a blow strikes the open core: a sharp crack of hard candy, a hissing burst of steam and a hurt groan of metal.
 */
#include "sound/voice_tank_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_hit(Chip *chip, float t)
{
    chip->smooth += 0.3f * (noise(chip, 0, (float)SYNTH_RATE / 3.0f) - chip->smooth);
    const float crack = noise(chip, 1, (float)SYNTH_RATE / 4.0f) * expf(-t / 0.02f) * 0.9f;
    const float hiss = chip->smooth * expf(-t / 0.3f) * fade_in(t, 0.01f) * 0.8f;
    const float groan = sinf(TAU * (220.0f - 140.0f * minf(t / 0.5f, 1.0f)) * t) * fade_in(t, 0.01f) * expf(-t / 0.3f) * 0.35f;
    return crack + hiss + groan;
}
