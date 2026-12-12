/*
 * voice_arena_door_rise.[ch] - SOUND_ARENA_DOOR_RISE: the Baron's iron door grows out of the ground behind him: a low grinding rumble that climbs, stone and iron scraping, with a few clanks as each row locks.
 */
#include "sound/voice_arena_door_rise.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_arena_door_rise(Chip *chip, float t)
{
    chip->smooth += 0.08f * (noise(chip, 0, (float)SYNTH_RATE / 4.0f) - chip->smooth);
    const float rumble = sinf(TAU * (48.0f + 22.0f * t) * t) * 0.55f + chip->smooth * 1.6f;
    const float clank = sinf(TAU * 520.0f * t) * (fmodf(t, 0.12f) < 0.012f ? 1.0f : 0.0f) * 0.25f;
    return (rumble + clank) * fade_in(t, 0.05f) * (1.0f - 0.4f * t / 0.7f);
}
