/*
 * voice_dialog_blip.[ch] - SOUND_DIALOG_BLIP (see the header).
 */
#include "sound/voice_dialog_blip.h"

#include <math.h>

#include "core/mathutil.h"

float voice_dialog_blip(Chip *chip, float t)
{
    (void)chip;
    const float duration = 0.035f;
    const float f = 920.0f;
    const float body = 0.6f * pulse_at(f, t, 0.5f) + 0.3f * sinf(TAU * f * t);
    return body * expf(-t / 0.014f) * fade_in(t, 0.002f) * minf((duration - t) / 0.01f, 1.0f);
}
