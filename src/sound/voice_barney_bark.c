/*
 * voice_barney_bark.[ch] - SOUND_BARNEY_BARK: "Woof, woof!": two round barks from the chest, the second a little higher, each a breath, a snap open and a throaty fall
 */
#include "sound/voice_barney_bark.h"

#include <math.h>

#include "core/mathutil.h"

#define BARK_TIME 0.17f

/* One bark: the voice jumps up and falls (`top` Hz at its height), rough at the start, with the breath behind it. */
static float bark(Chip *chip, int osc, float u, float top)
{
    if (u < 0.0f || u >= BARK_TIME) {
        return 0.0f;
    }
    const float share = u / BARK_TIME;
    const float f = share < 0.18f ? top * (0.62f + 0.38f * share / 0.18f) : top * (1.0f - 0.55f * (share - 0.18f) / 0.82f);
    const float throat = saw(chip, osc, f) * 0.30f + pulse(chip, osc + 1, f * 0.5f, 0.4f) * 0.16f + sinf(TAU * f * u) * 0.12f;
    const float rasp = noise(chip, osc / 2, 1500.0f) * (0.05f + 0.22f * expf(-u / 0.018f));
    return (throat * (1.0f + 0.35f * sinf(TAU * 62.0f * u)) + rasp) * fade_in(u, 0.006f) * fade_out(u, BARK_TIME);
}

float voice_barney_bark(Chip *chip, float t)
{
    return bark(chip, 0, t, 430.0f) + bark(chip, 2, t - 0.25f, 480.0f);
}
