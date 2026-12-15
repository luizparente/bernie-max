/*
 * voice_bell_deflect.[ch] - SOUND_BELL_DEFLECT: the staff's bubble stops an arrow: a glassy 'tink' and a shimmer that falls away
 */
#include "sound/voice_bell_deflect.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bell_deflect(Chip *chip, float t)
{
    (void)chip;
    const float tink = (sinf(TAU * 3300.0f * t) * 0.35f + sinf(TAU * 4950.0f * t) * 0.2f) * expf(-t / 0.035f);          /* the arrow struck on glass */
    const float fall = 5200.0f - 4200.0f * clampf(t / 0.35f, 0.0f, 1.0f);
    const float shimmer = sinf(TAU * fall * t) * 0.16f * expf(-t / 0.12f) * clampf(t / 0.02f, 0.0f, 1.0f);              /* the sparks falling away */
    return tink + shimmer;
}
