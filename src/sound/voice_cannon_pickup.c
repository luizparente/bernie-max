/*
 * voice_cannon_pickup.[ch] - SOUND_CANNON_PICKUP: the Peppermint Pop Cannon taken from its gift box: a ribbon 'ting', a cheerful rising arpeggio and a little pop of confetti.
 */
#include "sound/voice_cannon_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannon_pickup(Chip *chip, float t)
{
    const float notes[4] = { 784.0f, 988.0f, 1319.0f, 1568.0f };
    float out = 0.0f;
    for (int i = 0; i < 4; i++) {
        const float s = t - 0.07f * (float)i;
        if (s > 0.0f) {
            out += (sinf(TAU * notes[i] * s) + 0.3f * sinf(TAU * 2.0f * notes[i] * s)) * fade_in(s, 0.003f) * expf(-s / 0.14f) * 0.5f;
        }
    }
    const float pop = noise(chip, 0, (float)SYNTH_RATE / 4.0f) * expf(-t / 0.012f) * 0.4f;
    return out + pop;
}
