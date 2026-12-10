/*
 * voice_plane_dive.[ch] - SOUND_PLANE_DIVE: the nose dropping into a dive.
 */
#include "sound/voice_plane_dive.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plane_dive(Chip *chip, float t)
{
    const float drop = minf(t / 0.5f, 1.0f);
    const float whistle = sine(chip, 0, 1500.0f * powf(0.33f, drop)) * 0.28f + sine(chip, 1, 3000.0f * powf(0.33f, drop)) * 0.06f;
    const float engine = saw(chip, 2, 140.0f * powf(0.6f, drop)) * 0.28f;
    chip->smooth += 0.2f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float rush = chip->smooth * 1.5f * sinf(3.14159265f * minf(t / 0.55f, 1.0f));
    return fade_in(t, 0.02f) * fade_out(t, 0.55f) * (whistle + engine + rush);
}
