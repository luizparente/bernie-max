/*
 * voice_quake_rumble.c - SOUND_QUAKE_RUMBLE (see voice_quake_rumble.h).
 */
#include "sound/voice_quake_rumble.h"

#include <math.h>

#include "sound/synth.h"

#define LENGTH 3.0f

float voice_quake_rumble(Chip *chip, float t)
{
    const float env = powf(fmaxf(sinf((TAU / 2.0f) * t / LENGTH), 0.0f), 1.3f);
    const float growl = noise(chip, 0, 70.0f) * (0.6f + 0.4f * sinf(TAU * 5.5f * t)) * 0.5f;
    const float beat = sinf(TAU * 41.0f * t) * 0.32f + sinf(TAU * 47.0f * t + 1.0f) * 0.26f;            /* two tones 6 Hz apart: the floor's heave */
    const float crackle = noise(chip, 1, 1400.0f) * (0.5f + 0.5f * sinf(TAU * 11.0f * t)) * 0.1f;
    return (growl + beat + crackle) * env * 0.85f;
}
