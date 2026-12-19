/*
 * voice_cannoneer_hit.[ch] - SOUND_CANNONEER_HIT: a Frozen Cannoneer is thrown by the last blow: ice shattering and the clang of his cannon
 */
#include "sound/voice_cannoneer_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannoneer_hit(Chip *chip, float t)
{
    const float shatter = noise(chip, 0, 9500.0f) * 0.55f * expf(-t / 0.1f) + noise(chip, 1, 4500.0f) * 0.3f * expf(-t / 0.3f);
    const float clang = (sinf(TAU * 310.0f * t) * 0.4f + sinf(TAU * 835.0f * t) * 0.25f) * expf(-t / 0.28f);
    return shatter + (t > 0.05f ? clang : 0.0f);
}
