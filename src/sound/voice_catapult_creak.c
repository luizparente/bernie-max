/*
 * voice_catapult_creak.[ch] - SOUND_CATAPULT_CREAK: a catapult's arm is wound back: a long wooden groan that climbs, with the click of a ratchet
 */
#include "sound/voice_catapult_creak.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_catapult_creak(Chip *chip, float t)
{
    const float f = 90.0f + 130.0f * t + 14.0f * sinf(t * 40.0f);
    float out = saw(chip, 0, f) * 0.22f * fade_in(t, 0.08f) * fade_out(t, 0.7f) + noise(chip, 0, 900.0f) * 0.12f * fade_out(t, 0.7f);
    const float tick = fmodf(t * 14.0f, 1.0f);
    out += pulse(chip, 1, 1400.0f, 0.2f) * 0.1f * expf(-tick / 0.05f);
    return out;
}
