/*
 * voice_santa_ho.[ch] - SOUND_SANTA_HO: "ho! ho! ho!", round and deep, with a jingle
 */
#include "sound/voice_santa_ho.h"

float voice_santa_ho(Chip *chip, float t)
{
    const int ho = (int)(t / 0.36f);
    const float into = t - (float)ho * 0.36f;
    const float f = 168.0f - 12.0f * (float)ho - 120.0f * into;
    const float voice = saw(chip, 0, f) * 0.34f + pulse(chip, 1, f * 2.0f, 0.5f) * 0.2f + sine(chip, 2, f * 4.0f) * 0.14f;
    const float gate = ho < 3 ? fade_in(into, 0.04f) * fade_out(into, 0.3f) : 0.0f;
    return voice * gate * 1.8f + sine(chip, 3, 2093.0f) * 0.08f * fade_out(into, 0.08f) * fade_out(t, 1.15f);
}
