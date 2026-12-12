/*
 * voice_yoyo_catch.[ch] - SOUND_YOYO_CATCH: the yo-yo snaps back into his hand: a short 'tshk'.
 */
#include "sound/voice_yoyo_catch.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_yoyo_catch(Chip *chip, float t)
{
    return noise(chip, 0, 6000.0f) * 0.5f * expf(-t / 0.03f) + sinf(TAU * 1200.0f * t) * expf(-t / 0.04f) * 0.4f;
}
