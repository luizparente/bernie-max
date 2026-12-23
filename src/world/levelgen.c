#include "world/levelgen.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/level_boomerang.h"
#include "world/level_catacombs.h"
#include "world/level_cave.h"
#include "world/level_cemetery.h"
#include "world/level_clocktower.h"
#include "world/level_fort.h"
#include "world/level_falls.h"
#include "world/level_hotsprings.h"
#include "world/level_halls.h"
#include "world/level_hazards.h"
#include "world/level_lake.h"
#include "world/level_mine.h"
#include "world/level_sky.h"
#include "world/level_stables.h"
#include "world/level_slide.h"
#include "world/level_terraces.h"
#include "world/level_village.h"
#include "world/level_pass.h"
#include "world/level_wreck.h"
#include "world/level_workshop.h"

#define GOAL_FROM_END_COLS  6       /* the pole stands this far from the end */

bool level_generate(Level *level, const LevelParams *params, uint32_t seed)
{
    memset(level, 0, sizeof *level);

    LevelParams p = *params;
    level_params_sanitize(&p);
    if (!tilemap_init(&level->map, p.length_cols, LEVEL_ROWS)) {
        return false;
    }

    if (p.theme == LEVEL_THEME_SKY) {
        carve_sky(level, &p, seed);               /* open sky: no ground to lay, nothing to hurdle */
        return true;
    }

    if (p.theme == LEVEL_THEME_SLIDE) {
        if (!carve_slide(level, &p, seed)) {      /* a mountain, not tiles */
            tilemap_free(&level->map);
            return false;
        }
        return true;
    }

    if (p.theme == LEVEL_THEME_CLOCKTOWER) {
        level->theme = p.theme;
        carve_clocktower(level, &p, seed);        /* a tower of its own works, laid whole */
        return true;
    }
    if (p.theme == LEVEL_THEME_HOTSPRINGS) {
        level_build_hotsprings(level, &p, seed);      /* a walk of its own: pools, terraces, a geyser field, a cave and a climb (level_hotsprings.h) */
        return true;
    }

    Builder b = { .map = &level->map, .params = &p };
    rng_seed(&b.rng, seed);

    emit_flat(&b, p.start_cols, false);

    /* Hazard, then flat ground; repeat while one more of each still fits
     * ahead of the finish run. */
    const int limit = p.length_cols - p.finish_cols;
    for (;;) {
        if (p.theme == LEVEL_THEME_VILLAGE && village_underpass_due(&b, &level->village)) {
            village_emit_underpass(&b, &level->village);        /* the Licorice Underpass: flat street under a roof, once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_VILLAGE && village_falls_due(&b, &level->village)) {
            village_emit_falls(&b, &level->village);            /* Syrup Falls: back down to the base, where the syrup lies */
        }
        if (p.theme == LEVEL_THEME_WORKSHOP && workshop_hall_due(&b, &b.layout, limit)) {
            workshop_emit_hall(&b, &b.layout);                  /* the Paint and Packing Hall: a flat floor at the base, once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_PASS && pass_slope_due(&b, &b.pass_layout, limit)) {
            pass_emit_slope(&b, &b.pass_layout);                /* the Avalanche Slope: down to a valley and up again, once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_PASS && pass_graveyard_due(&b, &b.pass_layout, limit)) {
            pass_emit_graveyard(&b, &b.pass_layout);            /* the Frozen Graveyard's flat floor, once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_WRECK && wreck_gangway_due(&b, &b.wreck_layout, limit)) {
            wreck_emit_gangway(&b, &b.wreck_layout);            /* the gangway: two steps up from the ice to the deck, once */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_WRECK && wreck_hold_due(&b, &b.wreck_layout, limit)) {
            wreck_emit_hold(&b, &b.wreck_layout);               /* the Flooded Hold under the rigging's deck: once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_FORT && fort_maze_due(&b, &b.fort_layout, limit)) {
            fort_emit_maze(&b, &b.fort_layout);                 /* the Ice Maze Corridors: a stair up, a roofed lid over the dungeon, once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_FORT && fort_keep_due(&b, &b.fort_layout, limit)) {
            fort_emit_keep(&b, &b.fort_layout, limit);          /* the Keep Ascent: down into the inner ward and up three tiers to the roof, to the limit */
        }
        if (p.theme == LEVEL_THEME_STABLES && stables_loft_due(&b, &b.stables_layout, limit)) {
            stables_emit_loft(&b, &b.stables_layout);           /* the Hayloft Climb's stretch of floor: once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_FALLS && falls_climb_due(&b, &b.falls_layout, limit)) {
            falls_emit_climb(&b, &b.falls_layout);              /* the Cascade Climb: two walls of frozen waterfall, once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_MINE && mine_rail_due(&b, &b.mine_layout, limit)) {
            mine_emit_rail_start(&b, &b.mine_layout);           /* the Rail Run begins: the flat where the cart waits */
        }
        if (p.theme == LEVEL_THEME_MINE && mine_bay_due(&b, &b.mine_layout)) {
            mine_emit_bay(&b, &b.mine_layout);                  /* ...and ends in the torch's bay, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_MINE && mine_gilded_due(&b, &b.mine_layout, limit)) {
            mine_emit_gilded(&b, &b.mine_layout);              /* the Gilded Cavern: a raised floor, once, then a landing */
            emit_flat(&b, p.flat_min_cols, false);
        }
        if (p.theme == LEVEL_THEME_MINE && mine_shaft_due(&b, &b.mine_layout, limit)) {
            mine_emit_shaft(&b, &b.mine_layout);                /* the Deep Shaft: a pit and the surface bank after it */
        }
        if (p.theme == LEVEL_THEME_HALLS) {
            halls_emit_parts(&b, limit);                        /* the palace's set pieces, each once, in the order of its rooms */
        }
        const Hazard h = plan_hazard(&b);
        if (h.kind == HAZARD_NONE ||
            b.col + h.cols + p.flat_min_cols > limit) {
            break;
        }
        emit_hazard(&b, &h);
        const int wanted = rng_range(&b.rng, p.flat_min_cols, p.flat_max_cols);
        emit_flat(&b, mini(wanted, limit - b.col), true);
    }
    if (p.theme == LEVEL_THEME_VILLAGE) {
        village_emit_foundry(&b, &level->village);              /* the gate and the arena: the floor drops to the base and runs flat to the end */
    }
    if (p.theme == LEVEL_THEME_WORKSHOP) {
        workshop_emit_exit(&b, &b.layout);                      /* the final belt: the floor drops to the base and runs flat to the end */
        level->workshop.layout = b.layout;
    }
    if (p.theme == LEVEL_THEME_PASS) {
        pass_emit_exit(&b, &b.pass_layout);                     /* the last run: a stair up to the crest, where the pole stands */
        level->pass.layout = b.pass_layout;
    }
    if (p.theme == LEVEL_THEME_WRECK) {
        wreck_emit_exit(&b, &b.wreck_layout);                   /* the last run to the pole */
        level->wreck.layout = b.wreck_layout;
    }
    if (p.theme == LEVEL_THEME_FORT) {
        fort_emit_exit(&b, &b.fort_layout);                     /* the last run to the pole on the roof */
        level->fort.layout = b.fort_layout;
    }
    if (p.theme == LEVEL_THEME_MINE) {
        level->mine.layout = b.mine_layout;
    }
    if (p.theme == LEVEL_THEME_STABLES) {
        stables_emit_exit(&b, &b.stables_layout);               /* the last run to the paddock gates and the pole */
        level->stables.layout = b.stables_layout;
    }
    if (p.theme == LEVEL_THEME_FALLS) {
        falls_emit_exit(&b, &b.falls_layout);                   /* the last run to the pole */
        level->falls.layout = b.falls_layout;
    }
    if (p.theme == LEVEL_THEME_CATACOMBS || p.theme == LEVEL_THEME_CEMETERY) {
        b.elevation = 0;                                        /* the ground of the fight lies at the base */
    }
    if (p.theme == LEVEL_THEME_HALLS) {
        halls_emit_exit(&b);                                    /* the throne terrace, up its last stairs */
        level->halls.layout = b.halls_layout;
    }
    emit_flat(&b, p.length_cols - b.col, false);

    level->spawn = (Vec2){ ((float)SPAWN_COL + 0.5f) * (float)TILE_SIZE,
                           (float)(BASE_SURFACE_ROW * TILE_SIZE) };
    level->goal_col = p.length_cols - GOAL_FROM_END_COLS - (p.theme == LEVEL_THEME_LAKE ? LAKE_RUNWAY_COLS : 0);   /* (a lake ends at a plane that needs a runway) */
    level->goal_row = surface_row(&b);
    level->theme = p.theme;
    if (p.theme == LEVEL_THEME_CAVE) {
        carve_cave(level, &p, seed);        /* no snow, no pines: the cave has its own things */
        return true;
    }
    if (p.theme == LEVEL_THEME_LAKE) {
        carve_lake(level, &p, seed);        /* by day, on the ice: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_VILLAGE) {
        carve_village(level, &p, seed);     /* sugar and icing: no pines, no canes, no snowmen; its own creatures */
        return true;
    }
    if (p.theme == LEVEL_THEME_WORKSHOP) {
        carve_workshop(level, &p, seed);    /* belts, machines and tin soldiers: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_PASS) {
        carve_pass(level, &p, seed);        /* moonlit snow, bones and wind: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_WRECK) {
        carve_wreck(level, &p, seed);       /* planks, ice and ghosts: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_FORT) {
        carve_fort(level, &p, seed);        /* packed snow, ice and a sneering baron: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_STABLES) {
        carve_stables(level, &p, seed);     /* timber, hay and lantern light: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_FALLS) {
        carve_falls(level, &p, seed);       /* ice, water and a harpoon: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_HALLS) {
        carve_halls(level, &p, seed);       /* mirrors, chandeliers and a queen's court: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_CATACOMBS) {
        carve_catacombs(level, &p, seed);   /* old stone, torches, Santa's cage: no pines, no canes, no snowmen */
        return true;
    }
    if (p.theme == LEVEL_THEME_CEMETERY) {
        carve_cemetery(level, &p, seed);    /* tombs, crows and ghosts */
        return true;
    }
    if (p.theme == LEVEL_THEME_MINE) {
        carve_mine(level, &p, seed);        /* darkness, rails and gold: no pines, no canes, no snowmen */
        return true;
    }
    carve_terraces(level, &p, seed);
    place_boomerang(level, &p, seed);
    (void)canes_place(&level->canes, &level->map, seed,
                      SPAWN_COL + CANE_EDGE_MARGIN_COLS,
                      level->goal_col - CANE_EDGE_MARGIN_COLS);
    (void)trees_place(&level->trees, &level->map, seed,
                      SPAWN_COL + TREE_EDGE_START_COLS,
                      level->goal_col - TREE_EDGE_END_COLS);
    (void)penguins_place(&level->penguins, &level->map, seed,
                        SPAWN_COL + PENGUIN_START_MARGIN_COLS,
                        level->goal_col - PENGUIN_END_MARGIN_COLS, 100);
    return true;
}

void level_free(Level *level)
{
    tilemap_free(&level->map);
    slide_course_free(level->slide);
    level->slide = NULL;
}

uint32_t level_next_seed(uint32_t seed)
{
    return rng_hash(seed ^ 0xA5A5A5A5u);
}
