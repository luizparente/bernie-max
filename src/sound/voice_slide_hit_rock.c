/*
 * voice_slide_hit_rock.[ch] - SOUND_SLIDE_HIT_ROCK: the sledge strikes a boulder: a deep thud with a crack in it
 */
#include "sound/voice_slide_hit_rock.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_hit_rock(Chip *chip, float t)
{
    return sinf(TAU * (95.0f - 45.0f * t) * t) * 0.9f * expf(-t / 0.12f) + noise(chip, 0, 1200.0f) * 0.5f * expf(-t / 0.1f) + sinf(TAU * 310.0f * t) * 0.3f * expf(-t / 0.03f);
}
