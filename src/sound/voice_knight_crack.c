/*
 * voice_knight_crack.[ch] - SOUND_KNIGHT_CRACK: an ice knight's shield cracks on the first blow: a sharp crack, a low thump and tinkling splinters
 */
#include "sound/voice_knight_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_knight_crack(Chip *chip, float t)
{
    float out = noise(chip, 0, 5200.0f) * 0.6f * expf(-t / 0.035f) + sinf(TAU * 140.0f * t) * 0.5f * expf(-t / 0.09f);
    const float starts[3] = { 0.05f, 0.11f, 0.19f };
    const float freqs[3] = { 2300.0f, 3100.0f, 3900.0f };
    for (int i = 0; i < 3; i++) {
        const float u = t - starts[i];
        if (u > 0.0f) {
            out += sinf(TAU * freqs[i] * u) * 0.18f * expf(-u / 0.08f);
        }
    }
    return out;
}
