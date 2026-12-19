/*
 * level_slide.[ch] - What makes a level Glacier Slide (see level_slide.h).
 */
#include "world/level_slide.h"

#include <stddef.h>

#include "core/config.h"

bool carve_slide(Level *level, const LevelParams *p, uint32_t seed)
{
    level->theme = p->theme;
    level->slide = slide_course_build(seed, p->slide_density_percent);
    if (level->slide == NULL) {
        return false;
    }
    level->spawn = (Vec2){ level->slide->start_x, slide_ground_y(level->slide, level->slide->start_x) };
    level->goal_col = (int)(level->slide->finish_x / (float)TILE_SIZE);
    level->goal_row = 0;
    return true;
}
