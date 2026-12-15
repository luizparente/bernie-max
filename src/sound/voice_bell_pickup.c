/*
 * voice_bell_pickup.[ch] - SOUND_BELL_PICKUP: he pulls the Winter Staff from the snow: a silvery chime, three bells falling one after another
 */
#include "sound/voice_bell_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bell_pickup(Chip *chip, float t)
{
    (void)chip;
    float out = 0.0f;
    static const float hz[3] = { 2637.0f, 1976.0f, 1318.0f };
    for (int k = 0; k < 3; k++) {
        const float at = t - 0.12f * (float)k;
        if (at > 0.0f) {
            out += (sinf(TAU * hz[k] * at) * 0.3f + sinf(TAU * hz[k] * 2.76f * at) * 0.1f) * expf(-at / 0.4f);
        }
    }
    return out;
}
