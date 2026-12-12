/*
 * voice_trundler_clang.[ch] - SOUND_TRUNDLER_CLANG: a tin soldier is flung away: a bright 'tink' over a hollow 'tonk'.
 */
#include "sound/voice_trundler_clang.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trundler_clang(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * 1800.0f * t) * expf(-t / 0.04f) * 0.6f + sinf(TAU * 500.0f * t) * expf(-t / 0.1f) * 0.4f;
}
