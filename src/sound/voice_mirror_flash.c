/*
 * voice_mirror_flash.[ch] - SOUND_MIRROR_FLASH: the mirror flashes: a quick bright "shwing" of sunlight
 */
#include "sound/voice_mirror_flash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mirror_flash(Chip *chip, float t)
{
    const float f = 900.0f + 5200.0f * t;
    const float shine = sinf(TAU * f * t) * 0.24f * fade_in(t, 0.006f) * fade_out(t, 0.28f);
    return shine + noise(chip, 0, 10000.0f) * 0.14f * expf(-t / 0.05f) + sinf(TAU * 1760.0f * t) * 0.14f * expf(-t / 0.09f);
}
