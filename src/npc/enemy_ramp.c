#include "npc/enemy_ramp.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/tuning.h"

int enemy_ramp_gap(int gap, int col, int first_col, int last_col)
{
    const float length = (float)(last_col - first_col);
    const float progress = length > 0.0f ? clampf((float)(col - first_col) / length, 0.0f, 1.0f) : 0.0f;
    const int scaled = (int)lroundf((float)gap / (1.0f + ENEMY_END_GAIN * progress));
    return scaled < 1 ? 1 : scaled;
}
