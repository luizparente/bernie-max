/*
 * voice_vent_hiss.[ch] - SOUND_VENT_HISS: a vent grate is about to puff: a thin hiss that swells and a ping of hot iron.
 */
#include "sound/voice_vent_hiss.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_vent_hiss(Chip *chip, float t)
{
    const float u = t / 0.45f;
    const float hiss = noise(chip, 0, 10000.0f) * 0.7f * u * u;
    const float ping = sinf(TAU * 2093.0f * t) * 0.35f * expf(-t / 0.05f);
    return (hiss + ping) * fade_in(t, 0.002f) * fade_out(t, 0.45f);
}
