/*
 * voice_yoyo_spin.[ch] - SOUND_YOYO_SPIN: the yo-yo begins to spin round him: a rising whirring that wobbles.
 */
#include "sound/voice_yoyo_spin.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_yoyo_spin(Chip *chip, float t)
{
    (void)chip;
    const float u = t / 0.35f;
    return sinf(TAU * (500.0f + 900.0f * u) * t) * 0.4f * (0.6f + 0.4f * sinf(TAU * (20.0f + 30.0f * u) * t)) * fade_in(t, 0.02f) * fade_out(t, 0.35f);
}
