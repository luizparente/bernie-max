/*
 * voice_slide_surface_powder.[ch] - SOUND_SLIDE_SURFACE_POWDER: the runners plough into powder: a low soft hush that drags
 */
#include "sound/voice_slide_surface_powder.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_surface_powder(Chip *chip, float t)
{
    return noise(chip, 0, 900.0f) * 0.6f * fade_in(t, 0.1f) * fade_out(t, 0.45f) + noise(chip, 1, 300.0f) * 0.25f * fade_out(t, 0.45f);
}
