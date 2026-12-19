/*
 * voice_slide_land_soft.[ch] - SOUND_SLIDE_LAND_SOFT: a soft landing in the powder: a hushed 'fff-thup'
 */
#include "sound/voice_slide_land_soft.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_land_soft(Chip *chip, float t)
{
    return noise(chip, 0, 1800.0f) * 0.55f * expf(-t / 0.05f) + sinf(TAU * 110.0f * t) * 0.4f * expf(-t / 0.06f);
}
