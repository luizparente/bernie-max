/*
 * voice_snowball_hit.[ch] - SOUND_SNOWBALL_HIT: a mild soft "fump" as a ball
 *   bursts on anything.
 */
#include "sound/voice_snowball_hit.h"

#include <math.h>

#include "sound/synth.h"

float voice_snowball_hit(Chip *chip, float t)
{
    chip->smooth += 0.18f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float puff = chip->smooth * fade_in(t, 0.004f) * expf(-t / 0.04f);
    const float thump = sine(chip, 1, 70.0f + 60.0f * expf(-40.0f * t)) *
                        expf(-t / 0.05f);
    const float flakes = noise(chip, 1, 5000.0f) * expf(-t / 0.02f);
    return 2.4f * puff + 0.7f * thump + 0.12f * flakes;
}
