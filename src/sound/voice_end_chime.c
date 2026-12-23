/*
 * voice_end_chime.[ch] - SOUND_END_CHIME: a shimmering chord climbing as the words are written
 */
#include "sound/voice_end_chime.h"

#include "core/mathutil.h"

float voice_end_chime(Chip *chip, float t)
{
    static const float k_note[8] = { 523.25f, 659.25f, 783.99f, 1046.5f, 1318.5f, 1568.0f, 2093.0f, 2637.0f };
    const int step = (int)clampf(t / 0.16f, 0.0f, 7.0f);
    const float into = t - (float)step * 0.16f;
    const float run = sine(chip, 0, k_note[step]) * 0.4f * fade_out(into, step < 7 ? 0.5f : 1.2f);
    const float held = (sine(chip, 1, 523.25f) * 0.18f + sine(chip, 2, 783.99f) * 0.14f) * fade_in(t, 0.8f);
    return (run + held) * fade_out(t, 2.45f) * 1.6f;
}
