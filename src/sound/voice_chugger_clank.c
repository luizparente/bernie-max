/*
 * voice_chugger_clank.[ch] - SOUND_CHUGGER_CLANK: a blow bounces off the locomotive's body: a dull 'doink' that does nothing.
 */
#include "sound/voice_chugger_clank.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_chugger_clank(Chip *chip, float t)
{
    return sinf(TAU * 320.0f * t) * expf(-t / 0.07f) * 0.8f + noise(chip, 0, 1200.0f) * expf(-t / 0.02f) * 0.4f;
}
