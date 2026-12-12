/*
 * voice_attic_open.[ch] - SOUND_ATTIC_OPEN: the hidden loft's hatch swings open: a wooden creak, a rumble of dust and a hollow thud.
 */
#include "sound/voice_attic_open.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_attic_open(Chip *chip, float t)
{
    const float u = t / 1.0f;
    const float creak = sinf(TAU * (95.0f + 70.0f * u + 12.0f * sinf(TAU * 9.0f * t)) * t) * 0.3f * (0.4f + 0.6f * sinf(3.14159265f * fminf(u, 1.0f)));
    const float rumble = noise(chip, 0, 300.0f) * 0.4f * sinf(3.14159265f * fminf(u, 1.0f));
    const float dust = noise(chip, 1, 4000.0f) * 0.08f * (1.0f - u);
    const float thud = t > 0.8f ? sinf(TAU * 70.0f * (t - 0.8f)) * expf(-(t - 0.8f) / 0.06f) * 0.7f : 0.0f;
    return (creak + rumble + dust + thud) * fade_in(t, 0.02f) * fade_out(t, 1.0f);
}
