/*
 * voice_grunt_squish.[ch] - SOUND_GRUNT_SQUISH: a Grunt is stomped flat: a wet 'splut' that squeezes down in pitch, then a small springy 'boing' as Bernie bounces off it.
 */
#include "sound/voice_grunt_squish.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_grunt_squish(Chip *chip, float t)
{
    chip->smooth += 0.25f * (noise(chip, 0, (float)SYNTH_RATE / 2.5f) - chip->smooth);
    const float splut = sinf(TAU * (360.0f - 1500.0f * minf(t, 0.12f)) * t) * fade_in(t, 0.003f) * expf(-t / 0.05f);
    const float tb = t - 0.1f;
    const float boing = (tb > 0.0f) ? sinf(TAU * (260.0f + 520.0f * (1.0f - expf(-12.0f * tb)) + 14.0f * sinf(TAU * 30.0f * tb)) * tb) * fade_in(tb, 0.005f) * expf(-tb / 0.09f) * 0.6f : 0.0f;
    return 0.9f * splut + boing + chip->smooth * 0.5f * expf(-t / 0.04f);
}
