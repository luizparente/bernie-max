/*
 * voice_mover_clunk.[ch] - SOUND_MOVER_CLUNK: a catwalk, lift or piston reaches the end of its travel: a soft wooden 'clunk'.
 */
#include "sound/voice_mover_clunk.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mover_clunk(Chip *chip, float t)
{
    return sinf(TAU * 140.0f * t) * expf(-t / 0.04f) * 0.8f + noise(chip, 0, 2500.0f) * expf(-t / 0.015f) * 0.4f;
}
