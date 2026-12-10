/*
 * voice_gull_hit.[ch] - SOUND_GULL_HIT: a gull is struck: a high 'eek' that tumbles away with a puff of feathers.
 */
#include "sound/voice_gull_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gull_hit(Chip *chip, float t)
{
    const float freq = 3000.0f * expf(-3.5f * t) + 700.0f;
    chip->smooth += 0.2f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    return saw(chip, 0, freq) * 0.5f * fade_in(t, 0.004f) * fade_out(t, 0.3f) + chip->smooth * 0.7f * expf(-t / 0.05f);
}
