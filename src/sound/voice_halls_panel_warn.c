/*
 * voice_halls_panel_warn.[ch] - SOUND_HALLS_PANEL_WARN: a sliding mirror panel is about to move: a clear glass chime, twice
 */
#include "sound/voice_halls_panel_warn.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_panel_warn(Chip *chip, float t)
{
    (void)chip;
    const float one = (sinf(TAU * 1865.0f * t) + 0.4f * sinf(TAU * 4100.0f * t)) * 0.2f * expf(-t / 0.13f);
    const float two = t < 0.24f ? 0.0f : (sinf(TAU * 2349.0f * (t - 0.24f)) + 0.4f * sinf(TAU * 5200.0f * (t - 0.24f))) * 0.2f * expf(-(t - 0.24f) / 0.14f);
    return (one + two) * fade_out(t, 0.6f);
}
