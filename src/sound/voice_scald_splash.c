/*
 * voice_scald_splash.[ch] - SOUND_SCALD_SPLASH: he drops into the scalding water: a deep sploosh and a long angry hiss.
 */
#include "sound/voice_scald_splash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scald_splash(Chip *chip, float t)
{
    const float plunge = sinf(TAU * (55.0f + 200.0f * expf(-11.0f * t)) * t) * 0.6f * expf(-t / 0.16f);
    chip->smooth += 0.3f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float spray = chip->smooth * 1.1f * expf(-t / 0.14f);
    const float hiss = noise(chip, 1, 12000.0f) * 0.22f * fade_in(t, 0.12f) * fade_out(t - 0.1f, 0.7f) * (0.7f + 0.3f * sinf(TAU * 17.0f * t));
    return (plunge + spray + hiss) * fade_in(t, 0.003f) * fade_out(t, 0.8f);
}
