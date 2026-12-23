/*
 * voice_prism_tinkle.[ch] - SOUND_PRISM_TINKLE: a prism sprite circles: a faint tinkle of crystal
 */
#include "sound/voice_prism_tinkle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_prism_tinkle(Chip *chip, float t)
{
    (void)chip;
    const float a = sinf(TAU * 3136.0f * t) * 0.3f * expf(-t / 0.05f);
    const float b = t < 0.09f ? 0.0f : sinf(TAU * 3951.0f * (t - 0.09f)) * 0.24f * expf(-(t - 0.09f) / 0.06f);
    return a + b;
}
