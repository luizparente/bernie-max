/*
 * voice_yoyo_hit.[ch] - SOUND_YOYO_HIT: the yo-yo meets a foe: a brassy 'tonk'.
 */
#include "sound/voice_yoyo_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_yoyo_hit(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * 660.0f * t) * expf(-t / 0.07f) * 0.6f + sinf(TAU * 990.0f * t) * expf(-t / 0.05f) * 0.3f;
}
