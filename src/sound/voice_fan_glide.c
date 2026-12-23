/*
 * voice_fan_glide.[ch] - SOUND_FAN_GLIDE: the fan opens over his head and catches the air: a soft silken flutter.
 */
#include "sound/voice_fan_glide.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fan_glide(Chip *chip, float t)
{
    const float flutter = noise(chip, 0, 3200.0f) * 0.5f * (0.25f + 0.75f * pulse_at(17.0f, t, 0.4f));
    const float air = sine(chip, 0, 330.0f + 260.0f * t) * 0.22f;
    return (flutter * expf(-t / 0.2f) + air) * fade_in(t, 0.015f) * fade_out(t, 0.4f);
}
