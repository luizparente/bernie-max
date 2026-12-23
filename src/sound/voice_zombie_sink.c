/*
 * voice_zombie_sink.[ch] - SOUND_ZOMBIE_SINK: the ground takes it back
 */
#include "sound/voice_zombie_sink.h"

#include "core/mathutil.h"

float voice_zombie_sink(Chip *chip, float t)
{
    const float earth = noise(chip, 0, 1100.0f - 900.0f * clampf(t / 0.6f, 0.0f, 1.0f)) * 0.6f;
    return (earth + sine(chip, 0, 120.0f - 70.0f * clampf(t / 0.6f, 0.0f, 1.0f)) * 0.5f) * fade_in(t, 0.05f) * fade_out(t, 0.6f);
}
