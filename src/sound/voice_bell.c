/*
 * voice_bell.[ch] - A bell: a few detuned partials that ring and die away.
 *   Shared by the awake snowman and the boomerang.
 */
#include "sound/voice_bell.h"

#include <math.h>

#include "sound/chip.h"

float bell(float t)
{
    static const float roots[2] = { 233.08f, 325.0f };   /* A#3, and a flat E4 above it */
    static const float ratios[4] = { 1.0f, 2.76f, 5.40f, 8.93f };
    static const float levels[4] = { 1.0f, 0.6f, 0.35f, 0.2f };

    if (t < 0.0f) {
        return 0.0f;
    }
    float sum = 0.0f;
    for (int r = 0; r < 2; r++) {
        for (int p = 0; p < 4; p++) {
            const float ring = 0.55f / (1.0f + 0.4f * (float)p);
            sum += levels[p] * sinf(TAU * roots[r] * ratios[p] * t) *
                   expf(-t / ring);
        }
    }
    return 0.28f * fade_in(t, 0.002f) * sum;
}
