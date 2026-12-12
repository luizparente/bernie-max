/*
 * voice_yoyo_pickup.[ch] - SOUND_YOYO_PICKUP: the Clockwork Yo-Yo comes out of its gift box: a ribbon 'ting', a winding ratchet and a rising run.
 */
#include "sound/voice_yoyo_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_yoyo_pickup(Chip *chip, float t)
{
    float sum = sinf(TAU * 1760.0f * t) * expf(-t / 0.18f) * 0.4f;
    sum += fmodf(t * 40.0f, 1.0f) < 0.15f ? noise(chip, 0, 5000.0f) * 0.3f * fade_out(t, 0.3f) : 0.0f;
    for (int k = 0; k < 4; k++) {
        const float local = t - 0.25f - (float)k * 0.07f;
        sum += local > 0.0f ? sinf(TAU * (523.3f * powf(1.26f, (float)k)) * local) * expf(-local / 0.15f) * 0.4f : 0.0f;
    }
    return sum;
}
