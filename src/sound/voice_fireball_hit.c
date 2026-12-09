/*
 * voice_fireball_hit.[ch] - SOUND_FIREBALL_HIT: a sizzling "fsshh-pop" where a fireball meets rock or knocks something out.
 */
#include "sound/voice_fireball_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fireball_hit(Chip *chip, float t)
{
    chip->smooth += 0.55f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float hiss = (noise(chip, 1, (float)SYNTH_RATE / 3.0f) - chip->smooth) * 0.9f * fade_in(t, 0.002f) *
                       expf(-t / 0.10f);
    const float pop = sinf(TAU * (90.0f + 260.0f * expf(-40.0f * t)) * t) * expf(-t / 0.045f);
    const float spark = noise(chip, 2, 1400.0f) > 0.85f ? 0.4f * expf(-t / 0.12f) : 0.0f;
    return 0.8f * hiss + 0.9f * pop + 0.3f * spark;
}
