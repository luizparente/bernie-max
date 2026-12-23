/*
 * voice_fan_gale.[ch] - SOUND_FAN_GALE: the charged fan lets a gale go: a great sweep of wind across the screen, a crane's two-note cry in it.
 */
#include "sound/voice_fan_gale.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fan_gale(Chip *chip, float t)
{
    chip->smooth += (0.08f + 0.55f * sinf(3.14159265f * fminf(t / 0.95f, 1.0f))) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float wind = chip->smooth * 1.4f * fade_in(t, 0.06f) * fade_out(t, 0.95f);
    const float boom = sinf(TAU * (60.0f + 70.0f * expf(-9.0f * t)) * t) * 0.35f * expf(-t / 0.2f);
    const float f = t < 0.3f ? 1046.0f : 1397.0f;
    const float cry = t > 0.12f ? (sinf(TAU * (f + 30.0f * sinf(TAU * 7.0f * t)) * t) * 0.16f + sinf(TAU * f * 2.0f * t) * 0.05f) * fade_out(t - 0.12f, 0.65f) : 0.0f;
    return (wind + boom + cry) * fade_out(t, 0.95f);
}
