/*
 * voice_hag_burst.[ch] - SOUND_HAG_BURST: a hex fizzes out on the stones
 */
#include "sound/voice_hag_burst.h"

#include "core/mathutil.h"

float voice_hag_burst(Chip *chip, float t)
{
    const float fizz = noise(chip, 0, 6500.0f - 4000.0f * clampf(t / 0.3f, 0.0f, 1.0f)) * 0.6f * fade_out(t, 0.3f);
    const float f = 1320.0f - 220.0f * (float)((int)(t / 0.05f) % 4);
    return fizz + sine(chip, 0, f) * 0.3f * fade_out(t, 0.35f);
}
