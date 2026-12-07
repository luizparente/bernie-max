/*
 * voice_present_break.[ch] - SOUND_PRESENT_BREAK: paper crunch, a pop, then a
 *   sparkling arpeggio.
 */
#include "sound/voice_present_break.h"

#include <math.h>

float voice_present_break(Chip *chip, float t)
{
    static const float notes[5] = { 1046.5f, 1318.5f, 1568.0f, 2093.0f, 2637.0f };

    const float gate = noise(chip, 1, 700.0f) > 0.0f ? 1.0f : 0.3f;
    const float crunch = noise(chip, 0, 9000.0f) * gate * expf(-t / 0.035f);
    const float pop = sine(chip, 0, 220.0f + 380.0f * expf(-50.0f * t)) *
                      expf(-t / 0.04f);

    float sparkle = 0.0f;
    for (int k = 0; k < 5; k++) {
        const float local = t - 0.045f - 0.05f * (float)k;
        if (local >= 0.0f) {
            sparkle += (0.3f * pulse_at(notes[k], local, 0.25f) +
                        0.15f * sinf(TAU * 2.0f * notes[k] * local)) *
                       fade_in(local, 0.002f) * expf(-local / 0.09f);
        }
    }
    return 0.7f * crunch + 0.8f * pop + sparkle;
}
