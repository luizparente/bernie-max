/*
 * voice_slide_land_rough.[ch] - SOUND_SLIDE_LAND_ROUGH: a rough landing: a scrape of the runners and a thud
 */
#include "sound/voice_slide_land_rough.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_land_rough(Chip *chip, float t)
{
    return noise(chip, 0, 900.0f) * 0.6f * expf(-t / 0.2f) + noise(chip, 1, 3600.0f) * 0.3f * fade_out(t, 0.4f) * (0.6f + 0.4f * sinf(TAU * 35.0f * t)) + sinf(TAU * 90.0f * t) * 0.5f * expf(-t / 0.1f);
}
