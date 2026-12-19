/*
 * voice_cannoneer_fire.[ch] - SOUND_CANNONEER_FIRE: the deck cannon fires: a huge low boom, a flash of noise and the iron ringing after it
 */
#include "sound/voice_cannoneer_fire.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannoneer_fire(Chip *chip, float t)
{
    const float boom = sinf(TAU * (48.0f - 20.0f * minf(t, 0.4f)) * t) * expf(-t / 0.22f);
    const float blast = noise(chip, 0, 1400.0f) * 0.7f * expf(-t / 0.12f) + noise(chip, 1, 8000.0f) * 0.4f * expf(-t / 0.04f);
    const float ring = sinf(TAU * 210.0f * t) * 0.18f * expf(-t / 0.35f);
    return boom + blast + ring;
}
