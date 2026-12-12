/*
 * voice_chugger_arrive.[ch] - SOUND_CHUGGER_ARRIVE: the locomotive stops hard at the end of its track: a squeal of brakes and a hiss.
 */
#include "sound/voice_chugger_arrive.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_chugger_arrive(Chip *chip, float t)
{
    const float u = t / 0.5f;
    return (saw(chip, 0, 1100.0f * (1.0f - 0.4f * u)) * 0.15f + noise(chip, 0, 6000.0f) * 0.4f * expf(-t / 0.3f)) * fade_in(t, 0.02f);
}
