/*
 * voice_skull_break.[ch] - SOUND_SKULL_BREAK: old bone cracks and skitters
 */
#include "sound/voice_skull_break.h"

float voice_skull_break(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 3600.0f) * 0.7f * fade_out(t, 0.07f);
    const int click = (int)(t / 0.055f);
    const float into = t - (float)click * 0.055f;
    return crack + pulse(chip, 0, 700.0f - 90.0f * (float)click, 0.3f) * 0.4f * fade_out(into, 0.025f) * fade_out(t, 0.3f);
}
