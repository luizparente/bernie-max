/*
 * voice_gift_land.[ch] - SOUND_GIFT_LAND: far below, a small chime: it has found its home
 */
#include "sound/voice_gift_land.h"

float voice_gift_land(Chip *chip, float t)
{
    const float f = t < 0.09f ? 1046.5f : 1568.0f;
    return (sine(chip, 0, f) * 0.7f + sine(chip, 1, f * 2.0f) * 0.2f) * fade_out(t, 0.5f) * 1.3f;
}
