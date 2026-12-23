/*
 * voice_hag_swoop.[ch] - SOUND_HAG_SWOOP: she dives flat past him
 */
#include "sound/voice_hag_swoop.h"

#include <math.h>

#include "core/mathutil.h"

float voice_hag_swoop(Chip *chip, float t)
{
    const float u = clampf(t / 0.6f, 0.0f, 1.0f);
    const float rush = sinf(3.14159265f * u);
    return noise(chip, 0, 400.0f + 4200.0f * rush) * 0.8f * rush + saw(chip, 0, 210.0f - 90.0f * u) * 0.16f * rush;
}
