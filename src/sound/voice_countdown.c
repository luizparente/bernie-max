/*
 * voice_countdown.[ch] - SOUND_COUNTDOWN: a short, clean arcade bleep, one for
 *   each number counted down.
 */
#include "sound/voice_countdown.h"

float voice_countdown(Chip *chip, float t)
{
    (void)chip;
    const float hold = 0.07f;
    const float gate = t < hold ? 1.0f : fade_out(t - hold, 0.05f);
    const float tone = 0.7f * pulse_at(1046.5f, t, 0.5f) +
                       0.3f * pulse_at(523.25f, t, 0.5f);
    return tone * fade_in(t, 0.002f) * gate;
}
