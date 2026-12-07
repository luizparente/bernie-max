/*
 * level_boomerang.[ch] - Placing the golden boomerang: guaranteed, beside a
 *   snowman on a terrace, early in the level.
 */
#include "world/level_boomerang.h"

#include "world/level_terraces.h"

void place_boomerang(Level *level, const LevelParams *p, uint32_t seed)
{
    const int first = (int)((float)p->length_cols * BOOMERANG_FIRST_SHARE);
    const int last = (int)((float)p->length_cols * BOOMERANG_LAST_SHARE);

    if (boomerang_pickup_place_by_snowman(&level->boomerang, &level->map,
                                          &level->snowmen, seed, first, last)) {
        return;
    }
    /* (A level made with terraces switched off has no snowmen to put it by.) */
    if (p->terrace_percent > 0 && force_terrace(level, p, seed, first, last) &&
        boomerang_pickup_place_by_snowman(&level->boomerang, &level->map,
                                          &level->snowmen, seed, first, last)) {
        return;
    }
    /* No terrace fits anywhere in the stretch: it is stuck in the snow instead. */
    (void)boomerang_pickup_place(&level->boomerang, &level->map, seed, first, last);
}
