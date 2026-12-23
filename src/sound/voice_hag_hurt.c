/*
 * voice_hag_hurt.[ch] - SOUND_HAG_HURT: a sharp "yeow!"
 */
#include "sound/voice_hag_hurt.h"

float voice_hag_hurt(Chip *chip, float t)
{
    const float f = t < 0.1f ? 640.0f + 3600.0f * t : 1000.0f - 1500.0f * (t - 0.1f);
    return (pulse(chip, 0, f, 0.3f) * 0.45f + noise(chip, 0, 4000.0f) * 0.3f * fade_out(t, 0.05f)) * fade_out(t, 0.4f) * 1.4f;
}
