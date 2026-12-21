/*
 * voice_bridge_lower.[ch] - SOUND_BRIDGE_LOWER: a drawbridge lowers: a long rattle of chain links on a slowing winch, then the leaf's heavy thud and a puff of snow
 */
#include "sound/voice_bridge_lower.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bridge_lower(Chip *chip, float t)
{
    const float run = 0.95f;
    float out = 0.0f;
    if (t < run) {
        const float rate = 26.0f * (1.0f - 0.7f * t / run);                     /* links a second: it slows as the leaf comes down */
        const float tick = fmodf(t * rate, 1.0f);
        out += noise(chip, 0, 3600.0f) * 0.35f * expf(-tick / 0.12f) + pulse(chip, 0, 520.0f + 120.0f * sinf(t * 31.0f), 0.3f) * 0.12f * expf(-tick / 0.2f);
        out += sinf(TAU * 62.0f * t) * 0.18f * fade_in(t, 0.1f);                 /* the winch's groan under it */
    }
    const float u = t - run;
    if (u > 0.0f) {
        out += sinf(TAU * (70.0f - 25.0f * u) * u) * 0.8f * expf(-u / 0.12f) + noise(chip, 1, 1500.0f) * 0.4f * expf(-u / 0.1f);
    }
    return out * fade_out(t, 1.3f);
}
