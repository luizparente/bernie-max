/*
 * voice_wisp_hit.[ch] - SOUND_WISP_HIT: a kettle is struck: a tin 'bong' and its whistle running out of puff.
 */
#include "sound/voice_wisp_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wisp_hit(Chip *chip, float t)
{
    const float bong = (sinf(TAU * 392.0f * t) * 0.4f + sinf(TAU * 1046.0f * t) * 0.22f + sinf(TAU * 1661.0f * t) * 0.12f) * expf(-t / 0.12f);
    const float f = 2000.0f * expf(-3.6f * t) + 260.0f;
    const float deflate = sine(chip, 0, f) * 0.28f * fade_in(t, 0.05f) * fade_out(t, 0.45f);
    return (bong + deflate + noise(chip, 0, 7000.0f) * 0.18f * expf(-t / 0.03f)) * fade_in(t, 0.002f) * fade_out(t, 0.45f);
}
