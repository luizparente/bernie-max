/*
 * voice_mirror_bounce.[ch] - SOUND_MIRROR_BOUNCE: the beam glances off a mirror: a bright "pink"
 */
#include "sound/voice_mirror_bounce.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mirror_bounce(Chip *chip, float t)
{
    (void)chip;
    return (sinf(TAU * 2960.0f * t) * 0.28f + sinf(TAU * 4435.0f * t) * 0.1f) * expf(-t / 0.045f) * fade_out(t, 0.18f);
}
