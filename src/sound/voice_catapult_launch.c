/*
 * voice_catapult_launch.[ch] - SOUND_CATAPULT_LAUNCH: a catapult lets go: a snap of the arm and a whump as the snowball leaves
 */
#include "sound/voice_catapult_launch.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_catapult_launch(Chip *chip, float t)
{
    float out = noise(chip, 0, 3000.0f) * 0.55f * expf(-t / 0.03f) + sinf(TAU * (150.0f - 90.0f * t) * t) * 0.75f * expf(-t / 0.12f);
    out += sinf(TAU * (500.0f + 900.0f * t) * t) * 0.15f * expf(-t / 0.08f);       /* the ball whistles off */
    return out;
}
