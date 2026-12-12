/*
 * voice_jumper_burst.[ch] - SOUND_JUMPER_BURST: the lid flies open and the clown shoots up on its spring: a pop and a wobbling 'boi-oi-oing'.
 */
#include "sound/voice_jumper_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_jumper_burst(Chip *chip, float t)
{
    return sinf(TAU * (260.0f + 200.0f * sinf(TAU * 14.0f * t)) * t) * 0.6f * expf(-t / 0.25f) + noise(chip, 0, 3000.0f) * 0.5f * expf(-t / 0.02f);
}
