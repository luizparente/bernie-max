/*
 * voice_crusher_hit.[ch] - SOUND_CRUSHER_HIT: a blow lands on a Crusher and it does not break: a hard, hollow 'tonk' on a candy cane.
 */
#include "sound/voice_crusher_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crusher_hit(Chip *chip, float t)
{
    const float tonk = sinf(TAU * 520.0f * t) * expf(-t / 0.06f) + 0.5f * sinf(TAU * 1210.0f * t) * expf(-t / 0.04f) + 0.25f * sinf(TAU * 2260.0f * t) * expf(-t / 0.025f);
    return tonk * fade_in(t, 0.002f) + noise(chip, 0, (float)SYNTH_RATE / 2.0f) * expf(-t / 0.01f) * 0.3f;
}
