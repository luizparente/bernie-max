/*
 * voice_slide_surface_ice.[ch] - SOUND_SLIDE_SURFACE_ICE: the runners meet an ice patch: a glassy swish that rises
 */
#include "sound/voice_slide_surface_ice.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_surface_ice(Chip *chip, float t)
{
    return noise(chip, 0, 6500.0f) * 0.35f * fade_in(t, 0.05f) * fade_out(t, 0.4f) + sinf(TAU * (1800.0f + 2500.0f * t) * t) * 0.15f * fade_in(t, 0.08f) * fade_out(t, 0.4f);
}
