/*
 * voice_slide_land_hard.[ch] - SOUND_SLIDE_LAND_HARD: a hard landing: a heavy crash, a boom and a spray of snow
 */
#include "sound/voice_slide_land_hard.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_land_hard(Chip *chip, float t)
{
    return sinf(TAU * (70.0f - 30.0f * t) * t) * 0.9f * expf(-t / 0.16f) + noise(chip, 0, 700.0f) * 0.7f * expf(-t / 0.18f) + noise(chip, 1, 2600.0f) * 0.35f * expf(-t / 0.07f);
}
