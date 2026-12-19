/*
 * voice_slide_hit_stone.[ch] - SOUND_SLIDE_HIT_STONE: the sledge strikes a stone: a sharp wooden 'clack'
 */
#include "sound/voice_slide_hit_stone.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_hit_stone(Chip *chip, float t)
{
    return sinf(TAU * 520.0f * t) * 0.5f * expf(-t / 0.02f) + sinf(TAU * 1370.0f * t) * 0.3f * expf(-t / 0.015f) + noise(chip, 0, 6000.0f) * 0.4f * expf(-t / 0.01f);
}
