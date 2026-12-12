/*
 * voice_blob_stick.[ch] - SOUND_BLOB_STICK: icing lands on Bernie: a thick 'schlorp' that drags down in pitch, as if he were being glued to the street.
 */
#include "sound/voice_blob_stick.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_blob_stick(Chip *chip, float t)
{
    chip->smooth += 0.12f * (noise(chip, 0, (float)SYNTH_RATE / 3.0f) - chip->smooth);
    const float drag = sinf(TAU * (260.0f - 420.0f * minf(t, 0.3f) + 22.0f * sinf(TAU * 17.0f * t)) * t) * fade_in(t, 0.004f) * expf(-t / 0.16f);
    return drag + chip->smooth * 0.5f * expf(-t / 0.08f);
}
