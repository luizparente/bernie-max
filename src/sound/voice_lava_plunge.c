/*
 * voice_lava_plunge.[ch] - SOUND_LAVA_PLUNGE: a heavy wet "gloop" and a long hiss, for Bernie falling into the lava.
 */
#include "sound/voice_lava_plunge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_lava_plunge(Chip *chip, float t)
{
    chip->smooth += 0.2f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float steam = (noise(chip, 1, (float)SYNTH_RATE / 2.5f) - 0.5f * chip->smooth) * 0.6f * fade_in(t, 0.01f) *
                        expf(-t / 0.35f);
    const float gloop = sinf(TAU * (70.0f + 120.0f * expf(-9.0f * t)) * t) * expf(-t / 0.22f);
    const float gurgle = sinf(TAU * (140.0f + 60.0f * sinf(TAU * 14.0f * t)) * t) * fade_in(t, 0.06f) *
                         expf(-(t - 0.06f) / 0.25f) * 0.4f;
    return 0.9f * gloop + 0.4f * steam + gurgle;
}
