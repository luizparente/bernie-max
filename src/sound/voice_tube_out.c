/*
 * voice_tube_out.[ch] - SOUND_TUBE_OUT: ...and spits him out: a hollow pop and a hiss
 */
#include "sound/voice_tube_out.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tube_out(Chip *chip, float t)
{
    const float pop = sinf(TAU * (210.0f * t + 620.0f * t * t)) * 0.44f * expf(-t / 0.05f);
    const float hiss = noise(chip, 0, 5200.0f) * 0.16f * expf(-t / 0.14f);
    return (pop + hiss) * fade_in(t, 0.003f) * fade_out(t, 0.4f);
}
