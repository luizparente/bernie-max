/*
 * voice_penguin_banish.[ch] - SOUND_PENGUIN_BANISH: the finishing blow: a
 *   whack, a yell, a whistle sailing away, a twinkle.
 */
#include "sound/voice_penguin_banish.h"

#include <math.h>

#include "sound/voice_squawk.h"

float voice_penguin_banish(Chip *chip, float t)
{
    static const float twinkle[3] = { 3136.0f, 3951.0f, 4699.0f };

    const float click = noise(chip, 0, 14000.0f) * expf(-t / 0.01f);
    const float whack = sine(chip, 0, 70.0f + 200.0f * expf(-40.0f * t)) *
                        expf(-t / 0.09f);
    const float yell = squawk(chip, t - 0.03f, 560.0f, 0.8f, 0.3f);

    const float wt = t - 0.1f;
    const float whistle = wt > 0.0f
        ? sinf(TAU * (450.0f * wt + 300.0f * (1.0f - expf(-4.0f * wt)))) *
              fade_in(wt, 0.01f) * fade_out(wt, 0.6f)
        : 0.0f;

    float stars = 0.0f;
    for (int k = 0; k < 3; k++) {
        const float local = t - 0.55f - 0.07f * (float)k;
        if (local >= 0.0f) {
            stars += sinf(TAU * twinkle[k] * local) * fade_in(local, 0.002f) *
                     expf(-local / 0.08f);
        }
    }
    return 0.8f * click + 1.1f * whack + 0.5f * yell + 0.3f * whistle + 0.25f * stars;
}
