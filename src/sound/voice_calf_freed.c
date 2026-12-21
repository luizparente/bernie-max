/*
 * voice_calf_freed.[ch] - SOUND_CALF_FREED: the stall gate bursts open: a clatter of boards and a happy rising bleat
 */
#include "sound/voice_calf_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_calf_freed(Chip *chip, float t)
{
    const float boards = noise(chip, 0, 3400.0f) * 0.45f * expf(-t / 0.09f) + sinf(TAU * 190.0f * t) * 0.35f * expf(-t / 0.06f);
    const float bleat = t > 0.12f ? (pulse(chip, 0, 540.0f + 420.0f * clampf((t - 0.12f) / 0.3f, 0.0f, 1.0f), 0.35f) * 0.22f) * fade_out(t - 0.12f, 0.36f) * (0.7f + 0.3f * sinf(TAU * 24.0f * t)) : 0.0f;
    return boards + bleat;
}
