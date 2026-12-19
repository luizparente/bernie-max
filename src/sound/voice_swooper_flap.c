/*
 * voice_swooper_flap.[ch] - SOUND_SWOOPER_FLAP: a Swooper's wingbeat: a soft leathery flap, mild because it is frequent.
 */
#include "sound/voice_swooper_flap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swooper_flap(Chip *chip, float t)
{
    return noise(chip, 0, 1800.0f) * 0.45f * fade_in(t, 0.01f) * expf(-t / 0.03f);
}
