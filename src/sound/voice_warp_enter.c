/*
 * voice_warp_enter.[ch] - SOUND_WARP_ENTER: a toy chute swallows him: a hollow falling 'whoomp' down a pipe and a soft thunk.
 */
#include "sound/voice_warp_enter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_warp_enter(Chip *chip, float t)
{
    const float u = t / 0.55f;
    const float freq = 700.0f * expf(-2.2f * u) + 110.0f;
    const float whoomp = sinf(TAU * freq * t) * 0.5f * (1.0f - u * 0.5f) + sinf(TAU * freq * 2.0f * t) * 0.15f * (1.0f - u);
    const float rush = noise(chip, 0, 1400.0f) * 0.14f * sinf(3.14159265f * fminf(u, 1.0f));
    const float thunk = t > 0.4f ? sinf(TAU * 90.0f * (t - 0.4f)) * expf(-(t - 0.4f) / 0.04f) * 0.5f : 0.0f;
    return (whoomp + rush + thunk) * fade_in(t, 0.01f) * fade_out(t, 0.55f);
}
