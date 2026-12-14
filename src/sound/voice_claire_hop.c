/*
 * voice_claire_hop.[ch] - SOUND_CLAIRE_HOP (see the header).
 */
#include "sound/voice_claire_hop.h"

#include <math.h>

#include "core/mathutil.h"

float voice_claire_hop(Chip *chip, float t)
{
    (void)chip;
    const float duration = 0.36f;
    const float notes[3] = { 1318.5f, 1568.0f, 2093.0f };        /* E6 G6 C7 */
    const float step = 0.062f;
    float sum = 0.0f;
    for (int i = 0; i < 3; i++) {
        const float local = t - (float)i * step;
        if (local < 0.0f) {
            continue;
        }
        const float f = notes[i];
        const float decay = i == 2 ? 0.14f : 0.05f;             /* the last one rings on */
        const float body = 0.55f * sinf(TAU * f * local) + 0.18f * sinf(TAU * 2.0f * f * local) +
                           0.10f * pulse_at(f, local, 0.25f);
        const float tinkle = 0.12f * sinf(TAU * 3.0f * f * local) * expf(-local / 0.03f);
        sum += (body * expf(-local / decay) + tinkle) * fade_in(local, 0.002f);
    }
    return 0.7f * sum * minf((duration - t) / 0.06f, 1.0f);
}
