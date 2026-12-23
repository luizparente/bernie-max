/*
 * voice_weight_thud.[ch] - SOUND_WEIGHT_THUD: it reaches the bottom: a heavy iron thud
 */
#include "sound/voice_weight_thud.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_weight_thud(Chip *chip, float t)
{
    return (sinf(TAU * (78.0f * t - 40.0f * t * t)) * 0.5f * expf(-t / 0.11f) + noise(chip, 0, 700.0f) * 0.26f * expf(-t / 0.05f) + sinf(TAU * 910.0f * t) * 0.07f * expf(-t / 0.09f)) *
           fade_in(t, 0.002f) * fade_out(t, 0.35f);
}
