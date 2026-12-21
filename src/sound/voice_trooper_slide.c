/*
 * voice_trooper_slide.[ch] - SOUND_TROOPER_SLIDE: the trooper belly-slides over the ice: a long hiss of snow and a low scrape
 */
#include "sound/voice_trooper_slide.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trooper_slide(Chip *chip, float t)
{
    const float hiss = noise(chip, 0, 2100.0f) * 0.26f * fade_in(t, 0.08f) * fade_out(t, 0.5f);
    const float scrape = noise(chip, 1, 420.0f) * 0.22f * (0.6f + 0.4f * sinf(TAU * 7.0f * t)) * fade_out(t, 0.55f);
    return hiss + scrape;
}
