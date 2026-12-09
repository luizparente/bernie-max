/*
 * voice_fireball_throw.[ch] - SOUND_FIREBALL_THROW: a hot whoosh with a rising crackle, as the lantern lets a fireball go.
 */
#include "sound/voice_fireball_throw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fireball_throw(Chip *chip, float t)
{
    chip->smooth += (0.08f + 0.5f * minf(t / 0.2f, 1.0f)) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float whoosh = chip->smooth * 2.4f * fade_in(t, 0.004f) * fade_out(t, 0.30f);
    const float zip = pulse(chip, 1, 260.0f * powf(3.0f, minf(t / 0.12f, 1.0f)), 0.25f) * fade_in(t, 0.003f) *
                      expf(-t / 0.11f);
    const float crackle = noise(chip, 2, 900.0f) > 0.82f ? 0.5f * expf(-t / 0.18f) : 0.0f;
    return 0.8f * whoosh + 0.5f * zip + 0.35f * crackle;
}
