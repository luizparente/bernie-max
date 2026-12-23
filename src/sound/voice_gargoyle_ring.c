/*
 * voice_gargoyle_ring.[ch] - SOUND_GARGOYLE_RING: the ring of sound races out along the floor: a wavering hum falling away
 */
#include "sound/voice_gargoyle_ring.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gargoyle_ring(Chip *chip, float t)
{
    (void)chip;
    const float wobble = 0.6f + 0.4f * sinf(TAU * 13.0f * t);
    return (sinf(TAU * (520.0f * t - 170.0f * t * t)) * 0.3f + sinf(TAU * (783.0f * t - 260.0f * t * t)) * 0.18f) * wobble * fade_in(t, 0.05f) * fade_out(t, 0.8f);
}
