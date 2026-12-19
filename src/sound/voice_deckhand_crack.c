/*
 * voice_deckhand_crack.[ch] - SOUND_DECKHAND_CRACK: the frozen net round a trapped deckhand cracks: a creaking of stiff rope and a sharp snap
 */
#include "sound/voice_deckhand_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_deckhand_crack(Chip *chip, float t)
{
    const float creak = (saw(chip, 0, 140.0f + 30.0f * t) * 0.14f + noise(chip, 0, 1500.0f) * 0.15f) * fade_out(t, 0.35f);
    const float snap = t > 0.2f ? noise(chip, 1, 8200.0f) * 0.55f * expf(-(t - 0.2f) / 0.03f) : 0.0f;
    return creak + snap;
}
