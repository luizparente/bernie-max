/*
 * voice_curtain_part.[ch] - SOUND_CURTAIN_PART: the steam curtain is blown apart: a long sighing whoosh and a glassy shimmer from the cave behind.
 */
#include "sound/voice_curtain_part.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_curtain_part(Chip *chip, float t)
{
    chip->smooth += 0.4f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float sigh = chip->smooth * 1.1f * fade_in(t, 0.08f) * expf(-t / 0.3f);
    const float shimmer = (sinf(TAU * 1175.0f * t) * 0.14f + sinf(TAU * 1760.0f * t) * 0.11f + sinf(TAU * 2349.0f * t) * 0.08f)
                          * (0.6f + 0.4f * sinf(TAU * 9.0f * t)) * fade_in(t, 0.35f) * fade_out(t, 0.95f);
    return (sigh + shimmer) * fade_out(t, 0.95f);
}
