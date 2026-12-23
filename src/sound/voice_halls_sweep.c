/*
 * voice_halls_sweep.[ch] - SOUND_HALLS_SWEEP: a low chandelier swings through: a whoosh with its crystals jingling
 */
#include "sound/voice_halls_sweep.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_sweep(Chip *chip, float t)
{
    const float whoosh = noise(chip, 0, 1600.0f + 2400.0f * fade_out(fabsf(t - 0.3f), 0.3f)) * 0.26f * fade_in(t, 0.25f) * fade_out(t, 0.6f);
    const float jingle = (sinf(TAU * 2794.0f * t) * pulse_at(11.0f, t, 0.25f) + sinf(TAU * 3729.0f * t) * pulse_at(15.0f, t, 0.2f)) * 0.07f * fade_out(t, 0.6f);
    return whoosh + jingle;
}
