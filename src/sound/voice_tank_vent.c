/*
 * voice_tank_vent.[ch] - SOUND_TANK_VENT: the tank's core opens and it vents: a long 'psssshhh' of steam with a bell-like ping as the hatch swings.
 */
#include "sound/voice_tank_vent.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_vent(Chip *chip, float t)
{
    chip->smooth += 0.2f * (noise(chip, 0, (float)SYNTH_RATE / 3.0f) - chip->smooth);
    const float steam = chip->smooth * fade_in(t, 0.05f) * expf(-t / 0.35f) * (0.8f + 0.2f * sinf(TAU * 9.0f * t));
    const float ping = sinf(TAU * 1480.0f * t) * expf(-t / 0.09f) * 0.25f + sinf(TAU * 2220.0f * t) * expf(-t / 0.05f) * 0.1f;
    return steam * 1.2f + ping;
}
