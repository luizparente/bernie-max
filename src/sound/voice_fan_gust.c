/*
 * voice_fan_gust.[ch] - SOUND_FAN_GUST: one beat of the fan: the silk snaps and a puff of wind rushes off.
 */
#include "sound/voice_fan_gust.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fan_gust(Chip *chip, float t)
{
    const float snap = noise(chip, 0, 5000.0f) * 0.4f * expf(-t / 0.015f);
    chip->smooth += (0.1f + 0.5f * sinf(3.14159265f * t / 0.45f)) * (noise(chip, 1, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float wind = chip->smooth * 1.3f * sinf(3.14159265f * t / 0.45f);
    const float tone = sine(chip, 0, 640.0f - 500.0f * t) * 0.14f * fade_in(t, 0.04f) * fade_out(t, 0.4f);
    return (snap + wind + tone) * fade_in(t, 0.002f) * fade_out(t, 0.45f);
}
