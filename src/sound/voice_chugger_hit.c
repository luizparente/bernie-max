/*
 * voice_chugger_hit.[ch] - SOUND_CHUGGER_HIT: a blow lands on the locomotive's roof: a tin 'clank' and a burst of steam.
 */
#include "sound/voice_chugger_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_chugger_hit(Chip *chip, float t)
{
    return sinf(TAU * 900.0f * t) * expf(-t / 0.05f) * 0.7f + sinf(TAU * 1350.0f * t) * expf(-t / 0.07f) * 0.4f + noise(chip, 0, 7000.0f) * 0.4f * expf(-t / 0.2f);
}
