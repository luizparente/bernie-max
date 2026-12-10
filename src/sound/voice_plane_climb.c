/*
 * voice_plane_climb.[ch] - SOUND_PLANE_CLIMB: the engine opening up as the nose lifts.
 */
#include "sound/voice_plane_climb.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plane_climb(Chip *chip, float t)
{
    const float lift = minf(t / 0.4f, 1.0f);
    const float tone = saw(chip, 0, 110.0f * powf(1.55f, lift)) * 0.45f + pulse(chip, 1, 220.0f * powf(1.55f, lift), 0.4f) * 0.2f;
    chip->smooth += (0.05f + 0.3f * lift) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    return fade_in(t, 0.03f) * fade_out(t, 0.5f) * (tone + 1.3f * chip->smooth * lift);
}
