/*
 * voice_reins_hook.[ch] - SOUND_REINS_HOOK: the lasso catches an iron ring: a bright iron clink, a rope pulling tight and a short creak
 */
#include "sound/voice_reins_hook.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_reins_hook(Chip *chip, float t)
{
    const float clink = (sinf(TAU * 1480.0f * t) * 0.3f + sinf(TAU * 2610.0f * t) * 0.2f + sinf(TAU * 3690.0f * t) * 0.08f) * expf(-t / 0.07f);
    const float creak = t > 0.05f ? sinf(TAU * (150.0f + 90.0f * t) * t) * 0.22f * (0.6f + 0.4f * sinf(TAU * 30.0f * t)) * fade_out(t - 0.05f, 0.4f) : 0.0f;
    return clink + creak + noise(chip, 0, 3000.0f) * 0.2f * expf(-t / 0.03f);
}
