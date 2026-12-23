/*
 * voice_santa_cage_hit.[ch] - SOUND_SANTA_CAGE_HIT: his fist rings on the iron bars
 */
#include "sound/voice_santa_cage_hit.h"

float voice_santa_cage_hit(Chip *chip, float t)
{
    const float ring = sine(chip, 0, 523.0f) * 0.35f + sine(chip, 1, 791.0f) * 0.3f + sine(chip, 2, 1307.0f) * 0.22f;
    return ring * fade_out(t, 0.55f) * 1.4f + noise(chip, 0, 5000.0f) * 0.4f * fade_out(t, 0.04f);
}
