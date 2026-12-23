/*
 * voice_floor_crack.[ch] - SOUND_FLOOR_CRACK: the ice floor creaks and splits, quicker and quicker
 */
#include "sound/voice_floor_crack.h"

float voice_floor_crack(Chip *chip, float t)
{
    const float quick = t * (5.0f + 9.0f * t);
    const float into = (quick - (float)(int)quick) * 0.09f;
    const float snap = noise(chip, 0, 3400.0f) * 0.7f * fade_out(into, 0.025f);
    return snap + pulse(chip, 0, 240.0f - 100.0f * t, 0.1f) * 0.22f * fade_out(into, 0.05f);
}
