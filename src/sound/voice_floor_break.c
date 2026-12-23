/*
 * voice_floor_break.[ch] - SOUND_FLOOR_BREAK: it gives way, and they are falling
 */
#include "sound/voice_floor_break.h"

#include "core/mathutil.h"

float voice_floor_break(Chip *chip, float t)
{
    const float crash = noise(chip, 0, 2800.0f - 2000.0f * clampf(t / 0.5f, 0.0f, 1.0f)) * 0.65f * fade_out(t, 0.55f);
    const float fall = sine(chip, 0, 1100.0f - 850.0f * clampf(t / 1.1f, 0.0f, 1.0f)) * 0.35f * fade_in(t, 0.15f) * fade_out(t, 1.2f);
    return crash + fall;
}
