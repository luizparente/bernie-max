/*
 * voice_lava_spit.[ch] - SOUND_LAVA_SPIT: a lake throws a blob of fire up.
 */
#include "sound/voice_lava_spit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_lava_spit(Chip *chip, float t)
{
    const float thump = sinf(TAU * (70.0f + 260.0f * minf(t / 0.12f, 1.0f)) * t) * fade_in(t, 0.004f) * expf(-t / 0.10f);
    /* The hot rush: noise whose colour opens as the blob climbs. */
    chip->smooth += (0.08f + 0.5f * minf(t / 0.15f, 1.0f)) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float rush = chip->smooth * 1.8f * fade_in(t, 0.01f) * fade_out(t, 0.28f);
    const float crackle = noise(chip, 1, 6000.0f) * (fmodf(t * 47.0f, 1.0f) < 0.3f ? 0.22f : 0.0f) * fade_out(t, 0.28f);
    return 0.8f * thump + 0.6f * rush + crackle;
}
