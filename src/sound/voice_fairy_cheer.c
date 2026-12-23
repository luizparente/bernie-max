/*
 * voice_fairy_cheer.[ch] - SOUND_FAIRY_CHEER: a freed fairy sings one small bright note
 */
#include "sound/voice_fairy_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fairy_cheer(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (2349.0f + 220.0f * sinf(TAU * 9.0f * t)) * t) * 0.3f * fade_in(t, 0.03f) * fade_out(t, 0.26f);
}
