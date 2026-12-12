/*
 * voice_crusher_break.[ch] - SOUND_CRUSHER_BREAK: a Crusher breaks: a loud glassy shatter of hard candy, a cascade of tinkling bits and a falling 'sproing'.
 */
#include "sound/voice_crusher_break.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crusher_break(Chip *chip, float t)
{
    chip->smooth += 0.5f * (noise(chip, 0, (float)SYNTH_RATE / 5.0f) - chip->smooth);
    const float shatter = noise(chip, 1, (float)SYNTH_RATE / 3.0f) * expf(-t / 0.05f);
    const float bits = chip->smooth * ((sinf(TAU * 38.0f * t) > 0.0f) ? 1.0f : 0.2f) * expf(-t / 0.25f) * fade_in(t, 0.01f);
    const float spring = sinf(TAU * (900.0f - 700.0f * minf(t / 0.5f, 1.0f)) * t) * expf(-t / 0.2f) * 0.3f;
    return shatter * 0.9f + bits * 0.7f + spring;
}
