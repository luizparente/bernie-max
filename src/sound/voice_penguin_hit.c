/*
 * voice_penguin_hit.[ch] - SOUND_PENGUIN_HIT: the first blow, which it
 *   survives: a "bonk" and a squawk.
 */
#include "sound/voice_penguin_hit.h"

#include <math.h>

#include "sound/voice_squawk.h"

float voice_penguin_hit(Chip *chip, float t)
{
    const float click = noise(chip, 0, 16000.0f) * expf(-t / 0.006f);
    const float bonk = sine(chip, 0, 110.0f + 170.0f * expf(-45.0f * t)) *
                       expf(-t / 0.06f);
    return 0.7f * click + 1.0f * bonk + 0.45f * squawk(chip, t - 0.03f, 430.0f, 0.5f, 0.2f);
}
