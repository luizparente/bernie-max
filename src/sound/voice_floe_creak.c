/*
 * voice_floe_creak.[ch] - SOUND_FLOE_CREAK: a floe rocks under his weight: ice groaning and a slosh of water
 */
#include "sound/voice_floe_creak.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_floe_creak(Chip *chip, float t)
{
    const float groan = (pulse_at(120.0f + 30.0f * sinf(TAU * 3.0f * t), t, 0.45f) * 0.14f) * fade_in(t, 0.08f) * fade_out(t, 0.3f);
    const float slosh = noise(chip, 0, 900.0f) * 0.16f * (0.5f + 0.5f * sinf(TAU * 5.0f * t)) * fade_out(t, 0.5f);
    return groan + slosh;
}
