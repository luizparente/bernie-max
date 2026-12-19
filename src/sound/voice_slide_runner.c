/*
 * voice_slide_runner.[ch] - SOUND_SLIDE_RUNNER: a LOOP: the runners hissing over the snow (Sfx.engine; louder and higher the faster he goes, a whisper in the air)
 */
#include "sound/voice_slide_runner.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_runner(Chip *chip, float t)
{
    float air = 0.0f;
    for (int k = 0; k < 12; k++) {
        const float hz = 1.25f * (float)(1200 + 310 * k + (k * k * 53) % 97);       /* 1.5 .. 5 kHz, every one a multiple of 1.25 */
        const float swell = 0.5f + 0.5f * sinf(TAU * 1.25f * (float)(1 + k % 4) * t + (float)k * 2.3f);
        air += swell * sinf(TAU * hz * t + (float)k * 1.7f) / (1.0f + 0.1f * (float)k);
    }
    const float crunch = sinf(TAU * 17.5f * t) * sinf(TAU * 36.25f * t + 0.8f) * 0.3f;        /* the snow crunching under the runners */
    const float low = sinf(TAU * 50.0f * t) * 0.2f + sinf(TAU * 87.5f * t + 1.1f) * 0.12f;
    (void)chip;
    return 0.2f * air + 0.2f * crunch + low;
}
