/*
 * voice_ice_crack.[ch] - SOUND_ICE_CRACK: a new crack runs across the thin ice: a sharp, ringing 'tik-krrk'.
 */
#include "sound/voice_ice_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_ice_crack(Chip *chip, float t)
{
    const float snap = noise(chip, 0, 12000.0f) * expf(-t / 0.012f);
    const float run = pulse(chip, 1, 3400.0f - 2600.0f * fminf(t / 0.2f, 1.0f), 0.12f) * fade_in(t, 0.004f) * fade_out(t, 0.24f) * 0.4f;
    return snap * 0.8f + run + sinf(TAU * 160.0f * t) * 0.25f * expf(-t / 0.05f);
}
