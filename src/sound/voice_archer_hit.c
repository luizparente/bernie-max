/*
 * voice_archer_hit.[ch] - SOUND_ARCHER_HIT: a Bone Archer is struck: a clatter of bones and the bow clacking away
 */
#include "sound/voice_archer_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_archer_hit(Chip *chip, float t)
{
    float out = 0.0f;
    for (int k = 0; k < 6; k++) {
        const float at = t - 0.045f * (float)k;
        if (at > 0.0f) {
            out += sinf(TAU * (560.0f + 170.0f * (float)((k * 5) % 7)) * at) * expf(-at / 0.02f) * 0.33f;
        }
    }
    return out + noise(chip, 0, 5000.0f) * 0.3f * expf(-t / 0.04f);
}
