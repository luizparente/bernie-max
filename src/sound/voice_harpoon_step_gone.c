/*
 * voice_harpoon_step_gone.[ch] - SOUND_HARPOON_STEP_GONE: a harpoon step lets go of the wall: a small crack and a tinkle of ice falling
 */
#include "sound/voice_harpoon_step_gone.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_harpoon_step_gone(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 5200.0f) * 0.26f * expf(-t * 60.0f);
    const float tinkle = (sinf(TAU * 2900.0f * t) * 0.5f + sinf(TAU * 3700.0f * (t - 0.04f)) * (t > 0.04f ? 0.5f : 0.0f)) * 0.09f * expf(-t * 11.0f);
    return crack + tinkle;
}
