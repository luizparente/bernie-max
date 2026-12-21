/*
 * voice_scarecrow_rustle.[ch] - SOUND_SCARECROW_RUSTLE: the scarecrow shuffles: a dry rustle of straw, a soft scuff
 */
#include "sound/voice_scarecrow_rustle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scarecrow_rustle(Chip *chip, float t)
{
    const float scuff = noise(chip, 0, 3000.0f) * 0.5f * expf(-t / 0.05f);
    const float straw = t > 0.05f ? noise(chip, 1, 7400.0f) * 0.22f * fade_out(t - 0.05f, 0.11f) : 0.0f;
    return scuff + straw;
}
