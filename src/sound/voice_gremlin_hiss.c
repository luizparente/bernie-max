/*
 * voice_gremlin_hiss.[ch] - SOUND_GREMLIN_HISS: a Coal Gremlin turns at a ledge and hisses: a short breath of soot.
 */
#include "sound/voice_gremlin_hiss.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gremlin_hiss(Chip *chip, float t)
{
    return noise(chip, 0, 9000.0f) * 0.5f * fade_in(t, 0.03f) * expf(-t / 0.14f);
}
