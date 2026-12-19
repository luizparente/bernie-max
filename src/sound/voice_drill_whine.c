/*
 * voice_drill_whine.[ch] - SOUND_DRILL_WHINE: a drill-bit platform spins up: a metallic whine with a buzz.
 */
#include "sound/voice_drill_whine.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_drill_whine(Chip *chip, float t)
{
    (void)chip;
    return (sinf(TAU * (500.0f + 500.0f * t) * t) * 0.3f + pulse_at(120.0f + 60.0f * t, t, 0.3f) * 0.2f) * sinf((TAU / 2.0f) * t / 0.5f);
}
