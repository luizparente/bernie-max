/*
 * voice_slider_scrape.[ch] - SOUND_SLIDER_SCRAPE: a sliding ice block turns at the end of its rail: a grinding scrape and a dull knock
 */
#include "sound/voice_slider_scrape.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slider_scrape(Chip *chip, float t)
{
    float out = noise(chip, 0, 700.0f) * 0.3f * fade_in(t, 0.05f) * fade_out(t, 0.4f) + saw(chip, 0, 110.0f + 30.0f * sinf(t * 25.0f)) * 0.1f * fade_out(t, 0.4f);
    const float u = t - 0.38f;
    if (u > 0.0f) {
        out += sinf(TAU * 80.0f * u) * 0.5f * expf(-u / 0.05f);
    }
    return out;
}
