/*
 * voice_jumper_close.[ch] - SOUND_JUMPER_CLOSE: the spring folds back into its crate: a falling 'doing'.
 */
#include "sound/voice_jumper_close.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_jumper_close(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (150.0f + 700.0f * expf(-5.0f * t)) * t) * expf(-t / 0.12f);
}
