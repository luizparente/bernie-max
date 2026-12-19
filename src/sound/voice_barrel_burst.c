/*
 * voice_barrel_burst.[ch] - SOUND_BARREL_BURST: a cask, crate or cannonball bursts: a splintering crash of staves and a rattle of loose iron hoops
 */
#include "sound/voice_barrel_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_barrel_burst(Chip *chip, float t)
{
    const float smash = noise(chip, 0, 5200.0f) * 0.6f * expf(-t / 0.05f) + sinf(TAU * 110.0f * t) * 0.4f * expf(-t / 0.08f);
    float splinters = 0.0f;
    for (int i = 0; i < 6; i++) {
        const float s = t - 0.04f - 0.05f * (float)i;
        splinters += s > 0.0f ? noise(chip, 1, 4000.0f - 400.0f * (float)i) * 0.4f * expf(-s / 0.012f) : 0.0f;
    }
    const float hoop = t > 0.1f ? sinf(TAU * 1500.0f * t) * 0.1f * expf(-(t - 0.1f) / 0.15f) : 0.0f;
    return smash + splinters + hoop;
}
