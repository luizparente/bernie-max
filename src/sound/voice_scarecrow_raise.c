/*
 * voice_scarecrow_raise.[ch] - SOUND_SCARECROW_RAISE: the scarecrow cocks the pitchfork back: a rising wooden creak and a thin glint of iron
 */
#include "sound/voice_scarecrow_raise.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scarecrow_raise(Chip *chip, float t)
{
    (void)chip;
    const float creak = sinf(TAU * (180.0f + 220.0f * t) * t) * 0.25f * (0.6f + 0.4f * sinf(TAU * 26.0f * t)) * fade_out(t, 0.4f);
    const float ring = t > 0.22f ? sinf(TAU * 2640.0f * t) * 0.12f * fade_out(t - 0.22f, 0.18f) : 0.0f;
    return creak + ring;
}
