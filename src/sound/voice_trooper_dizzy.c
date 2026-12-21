/*
 * voice_trooper_dizzy.[ch] - SOUND_TROOPER_DIZZY: the trooper comes to a stop and wobbles: a slide-whistle "bwoo-oo-oo" that sways down
 */
#include "sound/voice_trooper_dizzy.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trooper_dizzy(Chip *chip, float t)
{
    const float bend = 640.0f - 280.0f * t + 70.0f * sinf(TAU * 6.0f * t);
    const float wob = sinf(TAU * bend * t) * 0.24f * fade_in(t, 0.02f) * fade_out(t, 0.4f);
    const float thud = t < 0.1f ? noise(chip, 0, 700.0f) * 0.2f * expf(-t * 40.0f) : 0.0f;
    return wob + thud;
}
