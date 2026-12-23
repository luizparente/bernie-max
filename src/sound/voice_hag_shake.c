/*
 * voice_hag_shake.[ch] - SOUND_HAG_SHAKE: she shakes the roof: a grinding rumble
 */
#include "sound/voice_hag_shake.h"

#include <math.h>

float voice_hag_shake(Chip *chip, float t)
{
    const float rumble = noise(chip, 0, 260.0f) * 0.6f + sine(chip, 0, 52.0f + 6.0f * sinf(TAU * 9.0f * t)) * 0.5f;
    return rumble * fade_in(t, 0.08f) * fade_out(t, 0.7f) * 1.3f;
}
