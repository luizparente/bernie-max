/*
 * voice_bat_wake.[ch] - SOUND_BAT_WAKE: an eerie rising squeal as a bat's eyes ignite.
 */
#include "sound/voice_bat_wake.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bat_wake(Chip *chip, float t)
{
    const float glide = 900.0f + 1500.0f * minf(t / 0.45f, 1.0f);
    const float warble = 1.0f + 0.04f * sinf(TAU * 26.0f * t);
    const float tone = sinf(TAU * glide * warble * t) + 0.6f * sinf(TAU * glide * 1.51f * t);
    chip->smooth += 0.3f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    return (0.5f * tone + 0.35f * chip->smooth) * fade_in(t, 0.04f) * fade_out(t, 0.50f);
}
