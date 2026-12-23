/*
 * voice_hag_shriek.[ch] - SOUND_HAG_SHRIEK: a furious screech: the next round is worse
 */
#include "sound/voice_hag_shriek.h"

#include <math.h>

#include "core/mathutil.h"

float voice_hag_shriek(Chip *chip, float t)
{
    const float f = 760.0f + 520.0f * clampf(t / 0.25f, 0.0f, 1.0f) + 60.0f * sinf(TAU * 31.0f * t);
    return (saw(chip, 0, f) * 0.3f + pulse(chip, 1, f * 1.01f, 0.2f) * 0.25f + noise(chip, 0, 5200.0f) * 0.12f) * fade_in(t, 0.03f) * fade_out(t, 0.8f) * 1.5f;
}
