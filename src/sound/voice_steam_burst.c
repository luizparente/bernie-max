/*
 * voice_steam_burst.[ch] - SOUND_STEAM_BURST: the jet: a loud rushing 'PSHHH' with a low thump of the valve.
 */
#include "sound/voice_steam_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_steam_burst(Chip *chip, float t)
{
    return noise(chip, 0, 9000.0f) * 0.7f * expf(-t / 0.35f) * fade_in(t, 0.004f) + sinf(TAU * 70.0f * t) * expf(-t / 0.12f) * 0.7f;
}
