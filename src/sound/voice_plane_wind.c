/*
 * voice_plane_wind.[ch] - SOUND_PLANE_WIND: the rush of air past the open cockpit and the wings, a loop.
 */
#include "sound/voice_plane_wind.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plane_wind(Chip *chip, float t)
{
    float air = 0.0f;
    for (int k = 0; k < 14; k++) {
        const float hz = 1.25f * (float)(240 + 130 * k + (k * k * 37) % 91);          /* 300 .. ~2.2k Hz, every one a multiple of 1.25 */
        const float swell = 0.5f + 0.5f * sinf(TAU * 1.25f * (float)(1 + k % 5) * t + (float)k * 1.9f);
        air += swell * sinf(TAU * hz * t + (float)k * 2.7f) / (1.0f + 0.12f * (float)k);
    }
    const float flutter = sinf(TAU * 12.5f * t) * sinf(TAU * 3.75f * t + 0.5f) * 0.25f;
    (void)chip;
    return 0.22f * air + 0.10f * flutter;
}
