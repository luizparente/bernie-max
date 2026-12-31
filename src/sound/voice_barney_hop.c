/*
 * voice_barney_hop.[ch] - SOUND_BARNEY_HOP: he hops in beside Bernie: four quick paws pattering down, and two happy pants
 */
#include "sound/voice_barney_hop.h"

#include <math.h>

#include "core/mathutil.h"

float voice_barney_hop(Chip *chip, float t)
{
    float sum = 0.0f;
    for (int i = 0; i < 4; i++) {
        const float u = t - (float)i * 0.045f;
        if (u >= 0.0f) {
            sum += sinf(TAU * (210.0f + 30.0f * (float)(i % 2)) * u) * 0.5f * expf(-u / 0.016f) * fade_in(u, 0.002f);
        }
    }
    for (int i = 0; i < 2; i++) {
        const float u = t - 0.21f - (float)i * 0.12f;
        if (u >= 0.0f && u < 0.1f) {
            sum += noise(chip, i, i == 0 ? 3200.0f : 2500.0f) * 0.22f * sinf(3.14159f * u / 0.1f);
        }
    }
    return sum;
}
