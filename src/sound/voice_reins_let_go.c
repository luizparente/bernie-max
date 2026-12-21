/*
 * voice_reins_let_go.[ch] - SOUND_REINS_LET_GO: he lets go of the rope: a quick rope slither and a soft whoosh as he flies off
 */
#include "sound/voice_reins_let_go.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_reins_let_go(Chip *chip, float t)
{
    const float slither = noise(chip, 0, 2600.0f - 1800.0f * t) * 0.3f * fade_out(t, 0.2f) * (0.6f + 0.4f * sinf(TAU * 50.0f * t));
    const float whoosh = noise(chip, 1, 1100.0f + 1600.0f * t) * 0.35f * sinf(3.14159f * clampf(t / 0.3f, 0.0f, 1.0f));
    return slither + whoosh;
}
