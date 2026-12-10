/*
 * voice_water_splash.[ch] - SOUND_WATER_SPLASH: something drops through the ice into the lake: a heavy 'sploosh' and the slop of the water.
 */
#include "sound/voice_water_splash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_water_splash(Chip *chip, float t)
{
    chip->smooth += (0.3f * expf(-t / 0.2f) + 0.05f) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float plunge = sinf(TAU * (60.0f + 220.0f * expf(-10.0f * t)) * t) * expf(-t / 0.2f);
    const float spray = chip->smooth * 2.5f * fade_in(t, 0.004f) * expf(-t / 0.3f);
    const float slop = sinf(TAU * (180.0f + 80.0f * sinf(TAU * 9.0f * t)) * t) * fade_in(t, 0.1f) * expf(-(t - 0.1f) / 0.3f) * 0.3f;
    return 0.8f * plunge + 0.6f * spray + slop;
}
