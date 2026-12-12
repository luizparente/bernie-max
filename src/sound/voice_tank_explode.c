/*
 * voice_tank_explode.[ch] - SOUND_TANK_EXPLODE: the tank blows apart: a deafening boom, a cascade of clanking iron and candy bits and a rising chime of relief.
 */
#include "sound/voice_tank_explode.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_explode(Chip *chip, float t)
{
    chip->smooth += 0.05f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float boom = sinf(TAU * (60.0f - 25.0f * minf(t / 0.6f, 1.0f)) * t) * fade_in(t, 0.003f) * expf(-t / 0.45f);
    const float debris = noise(chip, 1, (float)SYNTH_RATE / 4.0f) * ((sinf(TAU * 24.0f * t) > 0.0f) ? 1.0f : 0.3f) * expf(-t / 0.5f) * 0.4f;
    const float s = t - 0.6f;
    const float chime = s > 0.0f ? (sinf(TAU * 1568.0f * s) + 0.5f * sinf(TAU * 2349.0f * s)) * expf(-s / 0.3f) * 0.18f : 0.0f;
    return boom + chip->smooth * 1.5f * expf(-t / 0.5f) + debris + chime;
}
