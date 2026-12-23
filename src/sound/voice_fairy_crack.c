/*
 * voice_fairy_crack.[ch] - SOUND_FAIRY_CRACK: a snow-fairy's lantern cracks: a little snap and a hopeful tinkle
 */
#include "sound/voice_fairy_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fairy_crack(Chip *chip, float t)
{
    return noise(chip, 0, 7500.0f) * 0.28f * expf(-t / 0.03f) + sinf(TAU * (1900.0f + 1600.0f * t) * t) * 0.18f * fade_in(t, 0.05f) * fade_out(t, 0.34f);
}
