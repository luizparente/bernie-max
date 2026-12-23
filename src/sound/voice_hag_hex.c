/*
 * voice_hag_hex.[ch] - SOUND_HAG_HEX: the hex leaps off the wand
 */
#include "sound/voice_hag_hex.h"

#include "core/mathutil.h"

float voice_hag_hex(Chip *chip, float t)
{
    const float f = 1100.0f - 820.0f * clampf(t / 0.22f, 0.0f, 1.0f);
    return (pulse(chip, 0, f, 0.125f) * 0.55f + noise(chip, 0, 4200.0f) * 0.2f) * fade_out(t, 0.3f) * 1.3f;
}
