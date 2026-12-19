/*
 * voice_quake_heave.c - SOUND_QUAKE_HEAVE (see voice_quake_heave.h).
 */
#include "sound/voice_quake_heave.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_quake_heave(Chip *chip, float t)
{
    const float freq = 34.0f + 50.0f * expf(-25.0f * t);
    return sinf(TAU * freq * t) * fade_in(t, 0.003f) * expf(-t / 0.09f) * 0.8f + noise(chip, 0, 900.0f) * expf(-t / 0.05f) * 0.3f;
}
