/*
 * voice_slide_launch.[ch] - SOUND_SLIDE_LAUNCH: the kicker throws the sledge into the air: a rising whoosh and a sparkle at the top
 */
#include "sound/voice_slide_launch.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_launch(Chip *chip, float t)
{
    const float rise = fade_in(t, 0.08f) * fade_out(t, 0.55f);
    const float whoosh = noise(chip, 0, 2200.0f + 5000.0f * t) * 0.35f * rise;
    const float lift = sinf(TAU * (300.0f + 1900.0f * t) * t) * 0.28f * rise;
    const float spark = sinf(TAU * 3136.0f * t) * 0.12f * fade_in(t, 0.25f) * fade_out(t, 0.55f);       /* a glint at the top */
    return whoosh + lift + spark;
}
