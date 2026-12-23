/*
 * voice_gift_throw.[ch] - SOUND_GIFT_THROW: a present swished over the side
 */
#include "sound/voice_gift_throw.h"

#include <math.h>

#include "core/mathutil.h"

float voice_gift_throw(Chip *chip, float t)
{
    const float u = clampf(t / 0.3f, 0.0f, 1.0f);
    const float swish = noise(chip, 0, 1200.0f + 3600.0f * u) * 0.4f * sinf(3.14159265f * u);
    return swish + sine(chip, 0, t < 0.1f ? 880.0f : 1318.5f) * 0.45f * fade_out(t, 0.3f);
}
