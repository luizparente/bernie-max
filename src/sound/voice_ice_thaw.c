/*
 * voice_ice_thaw.[ch] - SOUND_ICE_THAW: the ice lets go: a soft crumble and a trickle of drops.
 */
#include "sound/voice_ice_thaw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_ice_thaw(Chip *chip, float t)
{
    chip->smooth += 0.2f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    float drops = 0.0f;
    for (int k = 0; k < 4; k++) {
        const float at = 0.1f + 0.09f * (float)k;
        if (t > at) {
            drops += sinf(TAU * (1500.0f + 250.0f * (float)k - 1200.0f * (t - at)) * (t - at)) * expf(-(t - at) / 0.04f) * 0.3f;
        }
    }
    return chip->smooth * 1.6f * fade_in(t, 0.004f) * expf(-t / 0.08f) + drops;
}
