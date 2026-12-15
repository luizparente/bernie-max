/*
 * voice_bell_ready.[ch] - SOUND_BELL_READY: the staff is charged: a quick rising shimmer of chimes
 */
#include "sound/voice_bell_ready.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bell_ready(Chip *chip, float t)
{
    (void)chip;
    return (sinf(TAU * (1200.0f + 2400.0f * t) * t) * 0.3f + sinf(TAU * (1800.0f + 3000.0f * t) * t) * 0.18f) * fade_in(t, 0.04f) * fade_out(t, 0.45f);
}
