/*
 * voice_coin.[ch] - SOUND_COIN: a bright rising two-note "bling", after
 *   Sonic's rings.
 */
#include "sound/voice_coin.h"

#include <math.h>

#include "core/mathutil.h"

float voice_coin(Chip *chip, float t)
{
    (void)chip;
    const float duration = 0.42f;
    const float f1 = 1568.0f;                       /* G6 */
    const float f2 = 2349.3f;                       /* D7 */
    const float change = 0.058f;
    float sum;

    if (t < change) {
        sum = (0.55f * sinf(TAU * f1 * t) + 0.22f * sinf(TAU * 2.0f * f1 * t) +
               0.14f * pulse_at(f1, t, 0.25f)) *
              fade_in(t, 0.002f) * expf(-t / 0.09f);
    } else {
        const float local = t - change;
        const float body = 0.55f * sinf(TAU * f2 * local) +
                           0.30f * sinf(TAU * f2 * 1.006f * local) +
                           0.16f * pulse_at(f2, local, 0.25f);
        const float tinkle = 0.22f * sinf(TAU * 4.0f * f2 * local) * expf(-local / 0.04f);
        sum = (body * expf(-local / 0.13f) + tinkle) * fade_in(local, 0.002f);
    }
    /* A short tail so it ends on silence. */
    return sum * minf((duration - t) / 0.06f, 1.0f);
}
