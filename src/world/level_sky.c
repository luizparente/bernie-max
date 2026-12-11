/*
 * level_sky.[ch] - What makes a level Aurora Ridge (see level_sky.h).
 */
#include "world/level_sky.h"

#include "core/config.h"
#include "core/tuning.h"
#include "npc/bird.h"
#include "world/level_builder.h"

void carve_sky(Level *level, const LevelParams *p, uint32_t seed)
{
    level->theme = p->theme;
    level->spawn = (Vec2){ PLANE_START_X, PLANE_START_Y };
    level->goal_col = p->length_cols - SKY_GOAL_FROM_END_COLS;
    level->goal_row = LEVEL_ROWS / 2;
    (void)birds_place(&level->birds, seed, BIRD_START_MARGIN_COLS, level->goal_col - BIRD_END_MARGIN_COLS);
}
