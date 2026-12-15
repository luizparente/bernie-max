/*
 * voice_pass_wind.[ch] - SOUND_PASS_WIND: a LOOP: Blizzard Pass's wind, a low moaning drone with slow swells (Sfx.wind; louder as a gust comes)
 */
#include "sound/voice_pass_wind.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_pass_wind(Chip *chip, float t)
{
    (void)chip;
    float air = 0.0f;
    for (int k = 0; k < 12; k++) {
        const float hz = 0.625f * (float)(90 + 21 * k + (k * k * 13) % 37);          /* 56 .. ~190 Hz, every one a multiple of 0.625 */
        const float swell = 0.5f + 0.5f * sinf(TAU * 0.625f * (float)(1 + k % 4) * t + (float)k * 2.1f);
        air += swell * sinf(TAU * hz * t + (float)k * 1.3f) / (1.0f + 0.18f * (float)k);
    }
    const float howl = sinf(TAU * 0.625f * 640.0f * t + 1.7f * sinf(TAU * 1.25f * t)) * (0.5f + 0.5f * sinf(TAU * 0.625f * t)) * 0.22f;
    return 0.3f * air + howl;
}
