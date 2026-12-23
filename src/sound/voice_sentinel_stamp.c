/*
 * voice_sentinel_stamp.[ch] - SOUND_SENTINEL_STAMP: the sentinel stamps: a great boom and the mirror floor splitting away from it
 */
#include "sound/voice_sentinel_stamp.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sentinel_stamp(Chip *chip, float t)
{
    const float boom = sinf(TAU * (70.0f - 34.0f * t) * t) * 0.55f * expf(-t / 0.18f);
    const float split = noise(chip, 0, 7600.0f - 6000.0f * t) * 0.3f * fade_out(t, 0.45f) * (0.4f + 0.6f * pulse_at(38.0f, t, 0.3f));
    const float glass = sinf(TAU * 1661.0f * t) * 0.08f * expf(-t / 0.2f);
    return boom + split + glass;
}
