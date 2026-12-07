/*
 * voice_hurt.[ch] - SOUND_HURT: a crunch of impact and a wobbling, sagging
 *   "ow".
 */
#include "sound/voice_hurt.h"

#include <math.h>

float voice_hurt(Chip *chip, float t)
{
    const float crunch = noise(chip, 0, 6000.0f) * expf(-t / 0.045f);
    const float thud = sine(chip, 1, 50.0f + 90.0f * expf(-30.0f * t)) *
                       expf(-t / 0.07f);
    const float sag = 1.0f - expf(-4.5f * t);                 /* 0 -> ~1 */
    const float wobble = 1.0f + 0.05f * sinf(TAU * 16.0f * t) * sag;
    const float freq = (880.0f - 650.0f * sag) * wobble;
    const float yelp = pulse(chip, 2, freq, 0.25f) *
                       fade_in(t, 0.004f) * fade_out(t, 0.38f);
    return 0.6f * crunch + 0.9f * thud + 0.55f * yelp;
}
