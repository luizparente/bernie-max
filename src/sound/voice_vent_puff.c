/*
 * voice_vent_puff.[ch] - SOUND_VENT_PUFF: a bathhouse vent grate puffs: an iron tick and a soft breath of steam.
 */
#include "sound/voice_vent_puff.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_vent_puff(Chip *chip, float t)
{
    const float tick = sinf(TAU * 1320.0f * t) * 0.3f * expf(-t / 0.012f);
    chip->smooth += 0.6f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float puff = (noise(chip, 1, 8000.0f) * 0.2f + chip->smooth * 0.55f) * fade_in(t, 0.05f) * expf(-t / 0.2f);
    return (tick + puff) * fade_in(t, 0.001f) * fade_out(t, 0.55f);
}
