/*
 * voice_mouse_cheer.[ch] - SOUND_MOUSE_CHEER: a freed mouse hops: one small squeak
 */
#include "sound/voice_mouse_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mouse_cheer(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (2300.0f * t + 3400.0f * t * t)) * 0.4f * expf(-t / 0.05f) * fade_in(t, 0.008f) * fade_out(t, 0.16f);
}
