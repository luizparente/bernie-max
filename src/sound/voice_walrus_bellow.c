/*
 * voice_walrus_bellow.[ch] - SOUND_WALRUS_BELLOW: the walrus rears up and bellows: a great low honk that swells, with a rasp in it
 */
#include "sound/voice_walrus_bellow.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_walrus_bellow(Chip *chip, float t)
{
    const float swell = fade_in(t, 0.25f) * fade_out(t, 0.3f);
    const float honk = (pulse_at(78.0f + 18.0f * sinf(TAU * 5.0f * t), t, 0.3f) * 0.26f + sinf(TAU * 156.0f * t) * 0.16f) * swell;
    const float rasp = noise(chip, 0, 520.0f) * 0.2f * swell;
    return honk + rasp;
}
