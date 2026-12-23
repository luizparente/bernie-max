/*
 * voice_halls_panel_slam.[ch] - SOUND_HALLS_PANEL_SLAM: the mirror panel slams back: a heavy glassy clap
 */
#include "sound/voice_halls_panel_slam.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_panel_slam(Chip *chip, float t)
{
    const float clap = noise(chip, 0, 4200.0f) * 0.4f * expf(-t / 0.035f);
    const float body = sinf(TAU * (110.0f - 70.0f * t) * t) * 0.42f * expf(-t / 0.1f);
    return clap + body + sinf(TAU * 1109.0f * t) * 0.09f * expf(-t / 0.14f);
}
