/*
 * voice_crow_clang.[ch] - SOUND_CROW_CLANG: the horseshoe lands: a bright ringing clang of iron on boards
 */
#include "sound/voice_crow_clang.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crow_clang(Chip *chip, float t)
{
    const float ring = (sinf(TAU * 740.0f * t) * 0.4f + sinf(TAU * 1975.0f * t) * 0.25f + sinf(TAU * 3120.0f * t) * 0.12f) * expf(-t / 0.14f);
    return ring + noise(chip, 0, 4000.0f) * 0.3f * expf(-t / 0.02f);
}
