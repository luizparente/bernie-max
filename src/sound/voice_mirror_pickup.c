/*
 * voice_mirror_pickup.[ch] - SOUND_MIRROR_PICKUP: the Sunlight Hand Mirror is lifted: a warm rising arpeggio of light
 */
#include "sound/voice_mirror_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mirror_pickup(Chip *chip, float t)
{
    static const float k_notes[5] = { 784.0f, 988.0f, 1175.0f, 1568.0f, 1976.0f };
    float sum = 0.0f;
    for (int i = 0; i < 5; i++) {
        const float at = t - 0.09f * (float)i;
        if (at >= 0.0f) {
            sum += (sinf(TAU * k_notes[i] * at) + 0.25f * sinf(TAU * k_notes[i] * 3.0f * at)) * 0.13f * expf(-at / 0.34f);
        }
    }
    return (sum + noise(chip, 0, 12000.0f) * 0.04f * fade_in(t, 0.2f) * expf(-t / 0.4f)) * fade_out(t, 0.95f);
}
