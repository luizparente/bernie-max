/*
 * voice_slide_land_clean.[ch] - SOUND_SLIDE_LAND_CLEAN: a clean landing, runners flat: a crisp crunch and a small bright ring
 */
#include "sound/voice_slide_land_clean.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_land_clean(Chip *chip, float t)
{
    return noise(chip, 0, 5200.0f) * 0.5f * expf(-t / 0.04f) + sinf(TAU * 140.0f * t) * 0.55f * expf(-t / 0.09f) + sinf(TAU * 880.0f * t) * 0.18f * expf(-t / 0.12f);
}
