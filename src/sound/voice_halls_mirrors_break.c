/*
 * voice_halls_mirrors_break.[ch] - SOUND_HALLS_MIRRORS_BREAK: the palace mirrors shatter into a shower of light
 */
#include "sound/voice_halls_mirrors_break.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_mirrors_break(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 10000.0f - 4500.0f * t) * 0.32f * expf(-t / 0.3f);
    const float rain = (sinf(TAU * 2489.0f * t) * pulse_at(29.0f, t, 0.3f) + sinf(TAU * 3136.0f * t) * pulse_at(23.0f, t, 0.3f) + sinf(TAU * 4186.0f * t) * pulse_at(19.0f, t, 0.25f)) * 0.09f * fade_out(t, 1.4f);
    const float low = sinf(TAU * 98.0f * t) * 0.24f * expf(-t / 0.25f);
    return burst + rain + low;
}
