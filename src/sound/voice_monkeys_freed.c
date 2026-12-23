/*
 * voice_monkeys_freed.[ch] - SOUND_MONKEYS_FREED: all five baby monkeys are free: temple bells running up a five-note scale and a chatter of delight as the coins rain.
 */
#include "sound/voice_monkeys_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_monkeys_freed(Chip *chip, float t)
{
    static const float k_scale[5] = { 587.3f, 659.3f, 784.0f, 880.0f, 1174.7f };
    float bells = 0.0f;
    for (int i = 0; i < 5; i++) {
        const float since = t - 0.12f * (float)i;
        if (since > 0.0f) {
            bells += (sinf(TAU * k_scale[i] * since) * 0.22f + sinf(TAU * k_scale[i] * 2.76f * since) * 0.08f) * expf(-since / 0.24f);
        }
    }
    const float syllable = fmodf(t, 0.11f);
    const float chatter = t > 0.55f ? sine(chip, 0, 900.0f + 2400.0f * syllable + 120.0f * sinf(TAU * 6.0f * t)) * 0.24f * fade_in(syllable, 0.01f) * fade_out(syllable, 0.09f) : 0.0f;
    return (bells + chatter) * fade_in(t, 0.002f) * fade_out(t, 1.1f);
}
