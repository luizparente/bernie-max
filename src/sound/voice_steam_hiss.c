/*
 * voice_steam_hiss.[ch] - SOUND_STEAM_HISS: a steam vent's warning: a rising 'pssssss' with a thin whistle on it.
 */
#include "sound/voice_steam_hiss.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_steam_hiss(Chip *chip, float t)
{
    const float u = t / 0.8f;
    const float hiss = noise(chip, 0, 5000.0f + 8000.0f * u) * (0.15f + 0.45f * u);
    return (hiss + sinf(TAU * (1800.0f + 900.0f * u) * t) * 0.05f) * fade_in(t, 0.08f) * fade_out(t, 0.8f);
}
