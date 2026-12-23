/*
 * voice_passage_grind.[ch] - SOUND_PASSAGE_GRIND: stone grinding on stone as the way opens
 */
#include "sound/voice_passage_grind.h"

#include <math.h>

float voice_passage_grind(Chip *chip, float t)
{
    const float grind = noise(chip, 0, 420.0f + 260.0f * sinf(TAU * 5.0f * t)) * 0.65f;
    const float deep = sine(chip, 0, 58.0f + 4.0f * sinf(TAU * 13.0f * t)) * 0.4f;
    return (grind + deep) * fade_in(t, 0.15f) * fade_out(t, 1.45f) * 1.2f;
}
