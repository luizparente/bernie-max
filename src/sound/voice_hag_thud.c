/*
 * voice_hag_thud.[ch] - SOUND_HAG_THUD: she lands in a heap
 */
#include "sound/voice_hag_thud.h"

#include "core/mathutil.h"

float voice_hag_thud(Chip *chip, float t)
{
    const float thump = sine(chip, 0, 96.0f - 60.0f * clampf(t / 0.2f, 0.0f, 1.0f)) * 0.9f * fade_out(t, 0.35f);
    return thump + noise(chip, 0, 1200.0f) * 0.45f * fade_out(t, 0.12f);
}
