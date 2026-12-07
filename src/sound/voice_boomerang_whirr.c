/*
 * voice_boomerang_whirr.[ch] - SOUND_BOOMERANG_WHIRR: the loop of the spin in
 *   the air, a steady chopping hum.
 */
#include "sound/voice_boomerang_whirr.h"

#include <math.h>

#include "sound/synth.h"

float voice_boomerang_whirr(Chip *chip, float t)
{
    const float pass = 0.5f + 0.5f * cosf(TAU * 7.5f * t);   /* 1 at each blade going by */
    const float swell = 0.25f + 0.75f * pass * pass;

    const float hum = sinf(TAU * 330.0f * t) + 0.5f * sinf(TAU * 495.0f * t + 0.6f) +
                      0.3f * sinf(TAU * 661.25f * t + 1.3f);
    chip->smooth += 0.16f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    chip->smooth_slow += 0.02f * (chip->smooth - chip->smooth_slow);
    const float air = (chip->smooth - chip->smooth_slow) * 5.0f;
    const float shimmer = sinf(TAU * 1761.25f * t) * (0.6f + 0.4f * sinf(TAU * 3.75f * t)) +
                          0.5f * sinf(TAU * 2642.5f * t + 0.8f);
    return swell * (0.55f * hum + air) + 0.07f * shimmer * (0.4f + 0.6f * pass);
}
