/*
 * voice_rock_creak.[ch] - SOUND_ROCK_CREAK: timber and stone complain overhead: a groan with a wobble, the warning of falling rock.
 */
#include "sound/voice_rock_creak.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_rock_creak(Chip *chip, float t)
{
    const float freq = 140.0f + 40.0f * sinf(TAU * 6.0f * t);
    const float swell = sinf((TAU / 2.0f) * t / 0.6f);
    return (sinf(TAU * freq * t) + 0.6f * sinf(TAU * freq * 2.03f * t) + 0.3f * sinf(TAU * freq * 3.1f * t)) * swell * 0.3f + noise(chip, 0, 600.0f) * swell * 0.1f;
}
