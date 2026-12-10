/*
 * voice_plane_backfire.[ch] - SOUND_PLANE_BACKFIRE: the pop and crackle of the engine when the throttle is cut.
 */
#include "sound/voice_plane_backfire.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plane_backfire(Chip *chip, float t)
{
    const float pop = noise(chip, 0, 9000.0f) * expf(-t / 0.035f) + sine(chip, 0, 130.0f * expf(-t / 0.05f) + 60.0f) * 0.8f * expf(-t / 0.07f);
    const float second = t > 0.11f ? noise(chip, 1, 6000.0f) * expf(-(t - 0.11f) / 0.025f) * 0.55f : 0.0f;
    const float third = t > 0.19f ? noise(chip, 2, 5000.0f) * expf(-(t - 0.19f) / 0.02f) * 0.35f : 0.0f;
    return fade_in(t, 0.001f) * (0.7f * pop + second + third);
}
