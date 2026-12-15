/*
 * voice_archer_draw.[ch] - SOUND_ARCHER_DRAW: a Bone Archer draws its bow: the creak of frozen sinew, with a faint eerie hum as the eyes light
 */
#include "sound/voice_archer_draw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_archer_draw(Chip *chip, float t)
{
    const float creak = sinf(TAU * (120.0f + 150.0f * t) * t) * (0.5f + 0.5f * sinf(TAU * 26.0f * t)) * 0.3f;
    const float hum = sinf(TAU * 620.0f * t) * 0.14f * fade_in(t, 0.3f);
    return (creak + hum + noise(chip, 0, 1500.0f) * 0.1f) * fade_out(t, 0.55f);
}
