/*
 * voice_slide_finish.[ch] - SOUND_SLIDE_FINISH: he flashes through the finish: a skidding whoosh and a two-note bell at the pole
 */
#include "sound/voice_slide_finish.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_finish(Chip *chip, float t)
{
    const float skid = noise(chip, 0, 3200.0f) * 0.5f * fade_in(t, 0.04f) * fade_out(t, 0.7f);
    float bell = 0.0f;
    if (t >= 0.3f) {
        bell += sinf(TAU * 1046.0f * (t - 0.3f)) * expf(-(t - 0.3f) / 0.2f);
    }
    if (t >= 0.45f) {
        bell += sinf(TAU * 1318.0f * (t - 0.45f)) * expf(-(t - 0.45f) / 0.25f);
    }
    return skid + bell * 0.3f;
}
