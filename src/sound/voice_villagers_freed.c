/*
 * voice_villagers_freed.[ch] - SOUND_VILLAGERS_FREED: the last villager is free: a bright fanfare of bells, a rising run and a shower of tinkling coins.
 */
#include "sound/voice_villagers_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_villagers_freed(Chip *chip, float t)
{
    const float notes[6] = { 523.0f, 659.0f, 784.0f, 1047.0f, 1319.0f, 1568.0f };
    float out = 0.0f;
    for (int i = 0; i < 6; i++) {
        const float s = t - 0.09f * (float)i;
        if (s > 0.0f) {
            out += (sinf(TAU * notes[i] * s) + 0.35f * sinf(TAU * 3.0f * notes[i] * s)) * fade_in(s, 0.003f) * expf(-s / 0.32f) * 0.3f;
        }
    }
    const float coins = noise(chip, 0, (float)SYNTH_RATE / 8.0f) * ((sinf(TAU * 22.0f * t) > 0.6f) ? 1.0f : 0.0f) * expf(-t / 0.5f) * 0.25f;
    return out + coins;
}
