/*
 * voice_slide_rumble_loop.[ch] - SOUND_SLIDE_RUMBLE_LOOP: a LOOP: the avalanche's roar, far behind and then close (Sfx.wind; grows as its haze fills the screen)
 */
#include "sound/voice_slide_rumble_loop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_rumble_loop(Chip *chip, float t)
{
    const float body = sinf(TAU * 25.0f * t) + 0.8f * sinf(TAU * 37.5f * t + 1.0f) + 0.6f * sinf(TAU * 50.0f * t + 2.0f) + 0.4f * sinf(TAU * 62.5f * t + 0.5f);
    const float churn = 0.6f + 0.4f * sinf(TAU * 6.25f * t);
    float roar = 0.0f;
    for (int k = 0; k < 10; k++) {
        const float hz = 1.25f * (float)(80 + 40 * k + (k * 29) % 31);               /* 100 .. 190 Hz of tumbling snow */
        roar += sinf(TAU * hz * t + (float)k * 2.1f) * (0.5f + 0.5f * sinf(TAU * 2.5f * (float)(1 + k % 3) * t + (float)k)) / (1.0f + 0.2f * (float)k);
    }
    (void)chip;
    return 0.32f * body * churn + 0.2f * roar;
}
