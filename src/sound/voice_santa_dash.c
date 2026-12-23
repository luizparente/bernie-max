/*
 * voice_santa_dash.[ch] - SOUND_SANTA_DASH: boots and jingle bells hurrying off
 */
#include "sound/voice_santa_dash.h"

float voice_santa_dash(Chip *chip, float t)
{
    const int step = (int)(t / 0.14f);
    const float into = t - (float)step * 0.14f;
    const float boot = noise(chip, 0, 700.0f) * 0.6f * fade_out(into, 0.05f);
    const float bell = (sine(chip, 0, 2349.0f) * 0.3f + sine(chip, 1, 2960.0f) * 0.2f) * fade_out(into, 0.1f);
    return (boot + bell) * fade_out(t, 0.75f) * 1.3f;
}
