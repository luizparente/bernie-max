/*
 * voice_ice_freeze.[ch] - SOUND_ICE_FREEZE: the Icy Sword freezes a foe: a bright crystalline 'ting' running up into a crackle of ice.
 */
#include "sound/voice_ice_freeze.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_ice_freeze(Chip *chip, float t)
{
    float ring = 0.0f;
    for (int k = 0; k < 4; k++) {
        const float at = 0.045f * (float)k;
        if (t > at) {
            ring += sinf(TAU * (1800.0f + 900.0f * (float)k) * (t - at)) * expf(-(t - at) / 0.12f) * (0.4f - 0.06f * (float)k);
        }
    }
    const float crackle = noise(chip, 0, 14000.0f) * 0.3f * fade_in(t, 0.03f) * expf(-(t - 0.03f) / 0.14f);
    return ring + crackle + sinf(TAU * 220.0f * t) * 0.2f * expf(-t / 0.04f);
}
