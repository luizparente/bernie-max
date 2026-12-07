/*
 * voice_snowball_throw.[ch] - SOUND_SNOWBALL_THROW: an arcade "bwip" shot with
 *   a quiet echo.
 */
#include "sound/voice_snowball_throw.h"

#include <math.h>

#include "core/mathutil.h"

/*
 * Snowball throw, for Bernie and the snowmen alike: a classic arcade shot. A
 * pulse wave zips up and drops away in steps while its width sweeps from thin
 * and nasal to square, and a quieter copy trails it a moment later, like the
 * echo of a coin-op cabinet.
 */
static float shot_freq(float t)
{
    const float s = stepped(t);
    if (s < 0.04f) {
        return 600.0f * powf(2.5f, s / 0.04f);                      /* 600 -> 1500 */
    }
    return 1500.0f * powf(0.3f, minf((s - 0.04f) / 0.12f, 1.0f));   /* 1500 -> 450 */
}

static float shot_voice(Chip *chip, int osc, float t)
{
    const float duty = 0.125f + 0.375f * minf(t / 0.16f, 1.0f);
    return pulse(chip, osc, shot_freq(t), duty) * fade_in(t, 0.002f);
}

float voice_snowball_throw(Chip *chip, float t)
{
    const float echo_t = t - 0.05f;
    const float main = shot_voice(chip, 0, t) * fade_out(t, 0.17f);
    const float echo = echo_t > 0.0f
        ? 0.35f * shot_voice(chip, 1, echo_t) * fade_out(echo_t, 0.17f)
        : 0.0f;
    return main + echo;
}
