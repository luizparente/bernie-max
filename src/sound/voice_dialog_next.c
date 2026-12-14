/*
 * voice_dialog_next.[ch] - SOUND_DIALOG_NEXT (see the header).
 */
#include "sound/voice_dialog_next.h"

#include <math.h>

#include "core/mathutil.h"

float voice_dialog_next(Chip *chip, float t)
{
    (void)chip;
    const float duration = 0.11f;
    const float f = t < 0.045f ? 660.0f : 880.0f;
    const float local = t < 0.045f ? t : t - 0.045f;
    const float body = 0.55f * pulse_at(f, local, 0.5f) + 0.3f * sinf(TAU * f * local);
    return body * expf(-local / 0.03f) * fade_in(local, 0.002f) * minf((duration - t) / 0.02f, 1.0f);
}
