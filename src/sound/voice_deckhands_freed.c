/*
 * voice_deckhands_freed.[ch] - SOUND_DECKHANDS_FREED: all five deckhands are free: a wide, warm rising shanty chord of brass and bells, as coins fall
 */
#include "sound/voice_deckhands_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_deckhands_freed(Chip *chip, float t)
{
    float chord = 0.0f;
    const float notes[4] = { 196.0f, 247.0f, 294.0f, 392.0f };
    for (int i = 0; i < 4; i++) {
        const float s = t - 0.12f * (float)i;
        chord += s > 0.0f ? (sinf(TAU * notes[i] * s) * 0.25f + sinf(TAU * notes[i] * 2.0f * s) * 0.1f) * expf(-s / 0.7f) : 0.0f;
    }
    const float coins = noise(chip, 0, 7000.0f) * 0.15f * (0.5f + 0.5f * sinf(TAU * 24.0f * t)) * fade_in(t, 0.3f) * fade_out(t, 1.2f);
    return chord + coins;
}
