/*
 * voice_bamboo_gate.[ch] - SOUND_BAMBOO_GATE: the bamboo gate draws up into the rock: poles knocking in a quickening run, a rope creaking.
 */
#include "sound/voice_bamboo_gate.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bamboo_gate(Chip *chip, float t)
{
    const float beat = fmodf(t * (6.0f + 7.0f * t), 1.0f);
    const float knock = (sinf(TAU * 300.0f * t) * 0.34f + sinf(TAU * 790.0f * t) * 0.18f) * expf(-beat / 0.12f) * fade_out(t, 0.75f);
    const float rope = saw(chip, 0, 90.0f + 60.0f * t + 10.0f * sinf(TAU * 13.0f * t)) * 0.16f;
    const float stop = t > 0.72f ? sinf(TAU * 110.0f * (t - 0.72f)) * 0.55f * expf(-(t - 0.72f) / 0.04f) : 0.0f;
    return (knock + rope + stop) * fade_in(t, 0.006f) * fade_out(t, 0.85f);
}
