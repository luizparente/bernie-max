/*
 * voice_sleigh_arrive.[ch] - SOUND_SLEIGH_ARRIVE: sleigh bells coming nearer
 */
#include "sound/voice_sleigh_arrive.h"

float voice_sleigh_arrive(Chip *chip, float t)
{
    const int shake = (int)(t / 0.13f);
    const float into = t - (float)shake * 0.13f;
    const float bells = sine(chip, 0, 2093.0f) * 0.3f + sine(chip, 1, 2637.0f) * 0.25f + sine(chip, 2, 3136.0f) * 0.15f + noise(chip, 0, 9000.0f) * 0.15f;
    return bells * fade_out(into, 0.11f) * fade_in(t, 0.9f) * fade_out(t, 1.7f) * 2.0f;
}
