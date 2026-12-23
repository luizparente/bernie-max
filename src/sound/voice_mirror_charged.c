/*
 * voice_mirror_charged.[ch] - SOUND_MIRROR_CHARGED: the mirror has gathered its light: one high clear "ting"
 */
#include "sound/voice_mirror_charged.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mirror_charged(Chip *chip, float t)
{
    (void)chip;
    return (sinf(TAU * 2637.0f * t) * 0.3f + sinf(TAU * 3951.0f * t) * 0.14f) * expf(-t / 0.12f) * fade_out(t, 0.35f);
}
