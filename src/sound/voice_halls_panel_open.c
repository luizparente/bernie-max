/*
 * voice_halls_panel_open.[ch] - SOUND_HALLS_PANEL_OPEN: the mirror panel slides aside: a long smooth glide of glass on silver
 */
#include "sound/voice_halls_panel_open.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_panel_open(Chip *chip, float t)
{
    const float glide = noise(chip, 0, 2600.0f + 1800.0f * t) * 0.22f * fade_in(t, 0.06f) * fade_out(t, 0.55f);
    return glide + sinf(TAU * (520.0f + 260.0f * t) * t) * 0.08f * fade_in(t, 0.05f) * fade_out(t, 0.55f);
}
