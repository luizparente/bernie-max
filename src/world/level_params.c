/*
 * level_params.c - Level parameters: the defaults for a difficulty and
 *   clamping hand-edited ones (declared in levelgen.h).
 */
#include "world/levelgen.h"

#include <math.h>

#include "core/mathutil.h"
#include "world/level_builder.h"

#define MIN_LENGTH_COLS     48

#define MAX_LENGTH_COLS     8192

#define MIN_START_COLS      6

#define MIN_FINISH_COLS     8

#define MAX_FLAT_COLS       64

#define MAX_WEIGHT          1000

#define MAX_BLOCK_COLS      8

#define MAX_BAR_COLS        8

static int lerp_int(int from, int to, float t)
{
    return from + (int)lroundf((float)(to - from) * t);
}

LevelParams level_params_for_difficulty(float difficulty)
{
    const float t = clampf(difficulty, 0.0f, 1.0f);

    /* Each pair is { gentle, demanding }. */
    const LevelParams params = {
        .length_cols           = LEVEL_LENGTH_COLS,
        .start_cols            = 10,
        .finish_cols           = 12,
        .flat_min_cols         = lerp_int(9, 5, t),
        .flat_max_cols         = lerp_int(18, 11, t),
        .pit_weight            = lerp_int(3, 5, t),
        .step_weight           = 3,
        .block_weight          = lerp_int(3, 4, t),
        .bar_weight            = lerp_int(2, 3, t),
        .pit_min_cols          = lerp_int(1, 2, t),
        .pit_max_cols          = lerp_int(2, 4, t),
        .step_max_rows         = lerp_int(1, 2, t),
        .max_elevation_rows    = lerp_int(2, 3, t),
        .block_max_rows        = lerp_int(1, 2, t),
        .block_max_cols        = lerp_int(2, 3, t),
        .block_present_percent = lerp_int(60, 25, t),
        .bar_min_cols          = lerp_int(2, 3, t),
        .bar_max_cols          = lerp_int(3, 4, t),
        .overhead_percent      = lerp_int(70, 40, t),
        .terrace_percent       = lerp_int(32, 22, t),
        .snowman_activate_percent = SNOWMAN_ACTIVATE_PERCENT,
        .snowman_late_percent     = SNOWMAN_LATE_PERCENT,
        .snowman_contact_percent  = SNOWMAN_CONTACT_PERCENT,
        .snowman_mirrored_percent = SNOWMAN_MIRRORED_PERCENT,
    };
    return params;
}

void level_params_sanitize(LevelParams *p)
{
    p->length_cols = clampi(p->length_cols, MIN_LENGTH_COLS,
                               MAX_LENGTH_COLS);
    p->start_cols = clampi(p->start_cols, MIN_START_COLS,
                              p->length_cols / 4);
    p->finish_cols = clampi(p->finish_cols, MIN_FINISH_COLS,
                               p->length_cols / 4);

    p->flat_min_cols = clampi(p->flat_min_cols, level_limit_recovery_cols(),
                                 MAX_FLAT_COLS);
    p->flat_max_cols = clampi(p->flat_max_cols, p->flat_min_cols,
                                 MAX_FLAT_COLS);

    p->pit_weight = clampi(p->pit_weight, 0, MAX_WEIGHT);
    p->step_weight = clampi(p->step_weight, 0, MAX_WEIGHT);
    p->block_weight = clampi(p->block_weight, 0, MAX_WEIGHT);
    p->bar_weight = clampi(p->bar_weight, 0, MAX_WEIGHT);

    p->pit_max_cols = clampi(p->pit_max_cols, 1, level_limit_pit_cols());
    p->pit_min_cols = clampi(p->pit_min_cols, 1, p->pit_max_cols);
    p->step_max_rows = clampi(p->step_max_rows, 0, level_limit_climb_rows());
    p->max_elevation_rows = clampi(p->max_elevation_rows, 0,
                                      MAX_ELEVATION_ROWS);
    p->block_max_rows = clampi(p->block_max_rows, 1,
                                  level_limit_climb_rows());
    p->block_max_cols = clampi(p->block_max_cols, 1, MAX_BLOCK_COLS);
    p->block_present_percent = clampi(p->block_present_percent, 0, 100);
    p->bar_max_cols = clampi(p->bar_max_cols, 1, MAX_BAR_COLS);
    p->bar_min_cols = clampi(p->bar_min_cols, 1, p->bar_max_cols);
    p->overhead_percent = clampi(p->overhead_percent, 0, 100);
    p->terrace_percent = clampi(p->terrace_percent, 0, 100);
    p->snowman_activate_percent = clampi(p->snowman_activate_percent, 0, 100);
    p->snowman_late_percent = clampi(p->snowman_late_percent, 0, 100);
    p->snowman_contact_percent = clampi(p->snowman_contact_percent, 0, 100);
    p->snowman_mirrored_percent = clampi(p->snowman_mirrored_percent, 0, 100);
}
