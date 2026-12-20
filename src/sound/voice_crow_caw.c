/*
 * voice_crow_caw.[ch] - SOUND_CROW_CAW: the crow ruffles up and caws: a harsh, cocky croak falling in pitch
 */
#include "sound/voice_crow_caw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crow_caw(Chip *chip, float t)
{
    const float f = 520.0f - 180.0f * clampf(t / 0.35f, 0.0f, 1.0f);
    const float body = (pulse(chip, 0, f, 0.35f) * 0.3f + saw(chip, 1, f * 0.5f) * 0.2f) * (0.6f + 0.4f * sinf(TAU * 44.0f * t));
    return body * fade_out(t, 0.5f) * fade_in(t, 0.02f) + noise(chip, 0, 3000.0f) * 0.12f * fade_out(t, 0.3f);
}
