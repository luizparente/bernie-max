/*
 * voice_halls_shatter.[ch] - SOUND_HALLS_SHATTER: an ice sculpture shatters, coins chinking out of it
 */
#include "sound/voice_halls_shatter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_shatter(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 8500.0f - 4000.0f * t) * 0.34f * expf(-t / 0.1f);
    const float chink = (sinf(TAU * 2093.0f * t) * pulse_at(13.0f, t, 0.3f) + sinf(TAU * 2794.0f * t) * pulse_at(9.0f, t, 0.3f)) * 0.14f * fade_in(t, 0.05f) * fade_out(t, 0.6f);
    return burst + chink;
}
