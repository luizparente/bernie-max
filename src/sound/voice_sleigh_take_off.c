/*
 * voice_sleigh_take_off.[ch] - SOUND_SLEIGH_TAKE_OFF: bells, a rush of air and they are up
 */
#include "sound/voice_sleigh_take_off.h"

#include <math.h>

#include "core/mathutil.h"

float voice_sleigh_take_off(Chip *chip, float t)
{
    const float u = clampf(t / 1.7f, 0.0f, 1.0f);
    const int shake = (int)(t / 0.11f);
    const float into = t - (float)shake * 0.11f;
    const float bells = (sine(chip, 0, 2093.0f) * 0.25f + sine(chip, 1, 2793.8f) * 0.2f) * fade_out(into, 0.1f);
    const float rush = noise(chip, 0, 500.0f + 3500.0f * u) * 0.35f * sinf(3.14159265f * u);
    return (bells + rush + sine(chip, 2, 262.0f + 524.0f * u) * 0.18f) * fade_in(t, 0.05f) * fade_out(t, 1.75f) * 1.4f;
}
