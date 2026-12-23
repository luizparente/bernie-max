/*
 * voice_santa_cage_break.[ch] - SOUND_SANTA_CAGE_BREAK: the bars burst apart and a bright chord answers
 */
#include "sound/voice_santa_cage_break.h"

#include "core/mathutil.h"

float voice_santa_cage_break(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 2600.0f) * 0.6f * fade_out(t, 0.25f) + sine(chip, 0, 392.0f - 200.0f * clampf(t / 0.3f, 0.0f, 1.0f)) * 0.4f * fade_out(t, 0.3f);
    static const float k_note[4] = { 523.25f, 659.25f, 783.99f, 1046.5f };
    const int step = (int)clampf((t - 0.2f) / 0.1f, 0.0f, 3.0f);
    const float chime = t > 0.2f ? pulse(chip, 1, k_note[step], 0.5f) * 0.3f * fade_out(t - 0.2f, 0.9f) : 0.0f;
    return burst + chime;
}
