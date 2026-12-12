/*
 * voice_yoyo_throw.[ch] - SOUND_YOYO_THROW: the yo-yo is thrown: a clockwork whirr that zips outward.
 */
#include "sound/voice_yoyo_throw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_yoyo_throw(Chip *chip, float t)
{
    const float u = t / 0.28f;
    return saw(chip, 0, 300.0f + 1400.0f * u) * 0.3f * fade_in(t, 0.01f) * fade_out(t, 0.28f) + noise(chip, 0, 5000.0f) * 0.15f * expf(-t / 0.05f);
}
