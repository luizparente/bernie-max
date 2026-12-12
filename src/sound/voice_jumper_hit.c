/*
 * voice_jumper_hit.[ch] - SOUND_JUMPER_HIT: the clown's head is knocked: a squeaky honk with a boing.
 */
#include "sound/voice_jumper_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_jumper_hit(Chip *chip, float t)
{
    return pulse(chip, 0, 500.0f + 700.0f * expf(-12.0f * t), 0.5f) * 0.5f * expf(-t / 0.15f) + sinf(TAU * (200.0f + 300.0f * t) * t) * 0.3f * expf(-t / 0.2f);
}
