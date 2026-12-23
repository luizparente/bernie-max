/*
 * voice_hag_dizzy.[ch] - SOUND_HAG_DIZZY: her head spins: little stars going round
 */
#include "sound/voice_hag_dizzy.h"

#include <math.h>

float voice_hag_dizzy(Chip *chip, float t)
{
    const int ping = (int)(t / 0.125f);
    const float into = t - (float)ping * 0.125f;
    static const float k_note[4] = { 1568.0f, 1318.5f, 1760.0f, 1174.7f };
    return (sine(chip, 0, k_note[ping % 4] + 18.0f * sinf(TAU * 7.0f * t)) * 0.7f) * fade_out(into, 0.12f) * fade_out(t, 1.1f) * 1.3f;
}
