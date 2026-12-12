/*
 * voice_chugger_down.[ch] - SOUND_CHUGGER_DOWN: the locomotive is tipped off its rails: a crash, falling clanks and a long hiss.
 */
#include "sound/voice_chugger_down.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_chugger_down(Chip *chip, float t)
{
    float sum = noise(chip, 0, 2500.0f) * expf(-t / 0.25f) * 0.6f;
    for (int k = 0; k < 4; k++) {
        const float local = t - (float)k * 0.11f;
        sum += local > 0.0f ? sinf(TAU * (900.0f - 160.0f * (float)k) * local) * expf(-local / 0.05f) * 0.45f : 0.0f;
    }
    return (sum + noise(chip, 1, 6000.0f) * 0.2f * fade_out(t, 0.8f)) * fade_in(t, 0.004f);
}
