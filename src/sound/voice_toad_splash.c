/*
 * voice_toad_splash.[ch] - SOUND_TOAD_SPLASH: the scalding arc comes down: a broad splat of water and a sizzle.
 */
#include "sound/voice_toad_splash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_toad_splash(Chip *chip, float t)
{
    chip->smooth += 0.35f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float splat = chip->smooth * 1.4f * expf(-t / 0.08f);
    const float sizzle = noise(chip, 1, 11000.0f) * 0.2f * fade_in(t, 0.05f) * expf(-t / 0.18f) * (0.6f + 0.4f * sinf(TAU * 31.0f * t));
    const float drop = sinf(TAU * (240.0f - 260.0f * t) * t) * 0.3f * expf(-t / 0.07f);
    return (splat + sizzle + drop) * fade_in(t, 0.003f) * fade_out(t, 0.45f);
}
