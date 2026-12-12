/*
 * voice_blob_splat.[ch] - SOUND_BLOB_SPLAT: a blob of icing bursts on the street or a wall: a soft wet 'splat' with a sticky tail.
 */
#include "sound/voice_blob_splat.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_blob_splat(Chip *chip, float t)
{
    chip->smooth += 0.3f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float body = sinf(TAU * (170.0f - 300.0f * minf(t, 0.08f)) * t) * fade_in(t, 0.002f) * expf(-t / 0.05f);
    const float tail = chip->smooth * (0.25f + 0.2f * sinf(TAU * 38.0f * t)) * expf(-t / 0.12f);
    return body + tail * 0.8f;
}
