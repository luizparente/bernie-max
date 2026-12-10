/*
 * voice_plane_engine.[ch] - SOUND_PLANE_ENGINE: the radial engine of the red biplane, a loop.
 */
#include "sound/voice_plane_engine.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plane_engine(Chip *chip, float t)
{
    const float fire = 0.5f + 0.5f * cosf(TAU * 25.0f * t);                 /* 1 as each cylinder fires */
    const float chop = 0.55f + 0.45f * fire * fire;
    const float drone = sinf(TAU * 75.0f * t) + 0.7f * sinf(TAU * 150.0f * t + 0.9f) + 0.5f * sinf(TAU * 225.0f * t + 2.1f) +
                        0.35f * sinf(TAU * 300.0f * t + 0.4f) + 0.22f * sinf(TAU * 450.0f * t + 1.7f);
    const float rattle = sinf(TAU * 25.0f * t) * 0.4f + sinf(TAU * 50.0f * t + 1.2f) * 0.25f;
    const float buzz = sinf(TAU * 1100.0f * t + 0.3f) * (0.5f + 0.5f * sinf(TAU * 2.5f * t)) * 0.08f;
    (void)chip;
    return chop * 0.42f * (drone + rattle) + buzz;
}
