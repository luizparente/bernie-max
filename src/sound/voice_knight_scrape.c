/*
 * voice_knight_scrape.[ch] - SOUND_KNIGHT_SCRAPE: an ice knight lowers its shield: a long rising scrape of ice on ice
 */
#include "sound/voice_knight_scrape.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_knight_scrape(Chip *chip, float t)
{
    const float rate = 3500.0f - 800.0f * t / 0.7f;
    const float rough = 0.55f + 0.45f * sinf(TAU * (11.0f + 9.0f * t) * t);
    return (noise(chip, 0, rate) * 0.4f * rough + saw(chip, 0, 120.0f + 90.0f * t / 0.7f) * 0.14f) * fade_in(t, 0.1f) * fade_out(t, 0.7f);
}
