/*
 * voice_pawl_snap.[ch] - SOUND_PAWL_SNAP: the pawl snaps across: hard steel on steel
 */
#include "sound/voice_pawl_snap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_pawl_snap(Chip *chip, float t)
{
    const float bite = noise(chip, 0, 9000.0f) * 0.42f * expf(-t / 0.018f);
    const float steel = (sinf(TAU * 1480.0f * t) * 0.22f + sinf(TAU * 2210.0f * t) * 0.14f) * expf(-t / 0.06f);
    return (bite + steel + sinf(TAU * 130.0f * t) * 0.34f * expf(-t / 0.035f)) * fade_in(t, 0.001f) * fade_out(t, 0.24f);
}
