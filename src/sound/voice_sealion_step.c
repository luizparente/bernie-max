/*
 * voice_sealion_step.[ch] - SOUND_SEALION_STEP: a sealion's heavy flipper slaps the ice: a deep 'thwump'.
 */
#include "sound/voice_sealion_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sealion_step(Chip *chip, float t)
{
    chip->smooth += 0.08f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    return sinf(TAU * (46.0f + 60.0f * expf(-30.0f * t)) * t) * expf(-t / 0.07f) + chip->smooth * 1.4f * expf(-t / 0.035f);
}
