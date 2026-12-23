/*
 * voice_halls_beam_on.[ch] - SOUND_HALLS_BEAM_ON: a fixed prism beam flashes on: a sharp snap of light
 */
#include "sound/voice_halls_beam_on.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_beam_on(Chip *chip, float t)
{
    return noise(chip, 0, 11000.0f) * 0.26f * expf(-t / 0.03f) + (sinf(TAU * 1245.0f * t) + sinf(TAU * 1867.0f * t)) * 0.13f * expf(-t / 0.08f) * fade_out(t, 0.3f);
}
