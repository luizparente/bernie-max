/*
 * voice_skull_fall.[ch] - SOUND_SKULL_FALL: a skull whistles down
 */
#include "sound/voice_skull_fall.h"

#include "core/mathutil.h"

float voice_skull_fall(Chip *chip, float t)
{
    return sine(chip, 0, 1450.0f - 1000.0f * clampf(t / 0.5f, 0.0f, 1.0f)) * 0.8f * fade_in(t, 0.05f) * fade_out(t, 0.55f);
}
