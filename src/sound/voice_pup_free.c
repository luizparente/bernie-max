/*
 * voice_pup_free.[ch] - SOUND_PUP_FREE: a pup's cell opens: bars clatter and a happy yip rises
 */
#include "sound/voice_pup_free.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_pup_free(Chip *chip, float t)
{
    float out = 0.0f;
    const float starts[4] = { 0.0f, 0.05f, 0.12f, 0.2f };
    for (int i = 0; i < 4; i++) {
        const float u = t - starts[i];
        if (u > 0.0f) {
            out += sinf(TAU * (1500.0f + 310.0f * (float)i) * u) * 0.14f * expf(-u / 0.05f) + noise(chip, 0, 3500.0f) * 0.12f * expf(-u / 0.03f);
        }
    }
    const float y = t - 0.3f;
    if (y > 0.0f && y < 0.25f) {
        out += pulse(chip, 1, 700.0f + 900.0f * y, 0.3f) * 0.25f * fade_in(y, 0.02f) * fade_out(y, 0.25f);
    }
    return out;
}
