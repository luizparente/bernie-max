/*
 * voice_gull_flap.[ch] - SOUND_GULL_FLAP: a gull's wings: a soft airy 'fwup'.
 */
#include "sound/voice_gull_flap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gull_flap(Chip *chip, float t)
{
    chip->smooth += 0.12f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    return chip->smooth * 2.2f * fade_in(t, 0.01f) * expf(-t / 0.045f) + sinf(TAU * 90.0f * t) * 0.2f * expf(-t / 0.05f);
}
