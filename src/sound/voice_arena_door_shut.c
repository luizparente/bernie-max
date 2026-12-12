/*
 * voice_arena_door_shut.[ch] - SOUND_ARENA_DOOR_SHUT: the door is whole: a heavy iron thud with a short low boom.
 */
#include "sound/voice_arena_door_shut.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_arena_door_shut(Chip *chip, float t)
{
    const float thud = sinf(TAU * 62.0f * t) * expf(-t / 0.14f);
    const float clang = (sinf(TAU * 310.0f * t) + 0.5f * sinf(TAU * 790.0f * t)) * expf(-t / 0.06f) * 0.35f;
    return (thud * 0.9f + clang + noise(chip, 1, (float)SYNTH_RATE / 6.0f) * expf(-t / 0.02f) * 0.4f);
}
