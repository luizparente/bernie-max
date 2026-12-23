/*
 * voice_passage_enter.[ch] - SOUND_PASSAGE_ENTER: the cold night air takes them
 */
#include "sound/voice_passage_enter.h"

#include <math.h>

#include "core/mathutil.h"

float voice_passage_enter(Chip *chip, float t)
{
    const float u = clampf(t / 0.7f, 0.0f, 1.0f);
    return (noise(chip, 0, 500.0f + 2400.0f * u) * 0.6f + sine(chip, 0, 392.0f + 392.0f * u) * 0.2f) * sinf(3.14159265f * u) * 1.3f;
}
