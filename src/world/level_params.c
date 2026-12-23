/*
 * level_params.c - Level parameters: the defaults for a difficulty and
 *   clamping hand-edited ones (declared in levelgen.h).
 */
#include "world/levelgen.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/tuning.h"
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
        .lava_field_weight     = 0,                 /* the cave turns them on (level_params_for_theme) */
        .lava_field_min_cols   = 10,
        .lava_field_max_cols   = 16,
        .lava_gap_min_cols     = 2,
        .lava_gap_max_cols     = 3,
        .thin_ice_weight       = 0,                 /* the lake turns these on */
        .crevasse_weight       = 0,                 /* the pass turns this on */
        .overhead_percent      = lerp_int(70, 40, t),
        .terrace_percent       = lerp_int(32, 22, t),
        .snowman_activate_percent = SNOWMAN_ACTIVATE_PERCENT,
        .snowman_late_percent     = SNOWMAN_LATE_PERCENT,
        .snowman_contact_percent  = SNOWMAN_CONTACT_PERCENT,
        .snowman_mirrored_percent = SNOWMAN_MIRRORED_PERCENT,
    };
    return params;
}

LevelParams level_params_for_theme(LevelTheme theme, float difficulty)
{
    LevelParams params = level_params_for_difficulty(difficulty);
    params.theme = theme;
    if (theme == LEVEL_THEME_CAVE) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(16, 22, t);    /* the lava lakes are what the cave is about: way, way more of them */
        params.flat_min_cols = lerp_int(6, 4, t);   /* ...and less floor between */
        params.flat_max_cols = lerp_int(10, 8, t);
        params.lava_field_weight = lerp_int(5, 8, t);       /* more of the much wider ones, of varying lengths, crossed on stones */
        params.lava_field_min_cols = lerp_int(9, 12, t);
        params.lava_field_max_cols = lerp_int(17, 28, t);
        params.lava_gap_min_cols = 2;
        params.lava_gap_max_cols = lerp_int(3, 4, t);
        params.terrace_percent = 0;                 /* no snowy ledges: the cave has its own constructs */
    }
    if (theme == LEVEL_THEME_LAKE) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = 0;                      /* no pits: the holes come from the ice breaking */
        params.thin_ice_weight = lerp_int(THIN_ICE_WEIGHT_MIN, THIN_ICE_WEIGHT_MAX, t);
        params.flat_min_cols = lerp_int(8, 6, t);   /* thin ice is the only thing in the way: fields of cracking ice with a little plain ice between, about half the ground */
        params.flat_max_cols = lerp_int(14, 10, t);
        params.block_weight = 0;                    /* a frozen lake is flat: no blocks, bars or steps on the floor... */
        params.bar_weight = 0;
        params.step_weight = 0;
        params.overhead_percent = 0;                /* ...its stones and presents float in clusters of their own (level_floaters.c) */
        params.terrace_percent = 0;
    }
    if (theme == LEVEL_THEME_VILLAGE) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(5, 7, t);          /* the pits are syrup (the same pit, a sticky one to fall into) */
        params.lava_field_weight = lerp_int(4, 6, t);   /* Syrup Falls: wide syrup fields, crossed on candy stones (the cave's lava fields, sweeter) */
        params.lava_field_min_cols = lerp_int(9, 12, t);
        params.lava_field_max_cols = lerp_int(16, 24, t);
        params.lava_gap_min_cols = 2;
        params.lava_gap_max_cols = lerp_int(3, 4, t);
        params.flat_min_cols = lerp_int(7, 5, t);
        params.flat_max_cols = lerp_int(13, 10, t);
        params.max_elevation_rows = 3;                  /* the rooftops climb as high as a level may */
        params.step_max_rows = 2;
        params.terrace_percent = 0;                     /* no snowy terraces: the rooftops are its own */
        params.finish_cols = VILLAGE_FOUNDRY_COLS;      /* the generator stops here; the gate and the arena are built (level_village.c) */
    }
    if (theme == LEVEL_THEME_WORKSHOP) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(5, 7, t);          /* gaps in the line, and the furnace's pits in the boiler hall (the zones shift them: level_workshop.c) */
        params.step_weight = 4;
        params.block_weight = lerp_int(4, 5, t);        /* crates and presses' plinths as blocks */
        params.flat_min_cols = lerp_int(9, 7, t);       /* long flat runs for belts and the chuggers' tracks */
        params.flat_max_cols = lerp_int(24, 18, t);
        params.max_elevation_rows = 3;                  /* the loft climbs as high as a level may */
        params.step_max_rows = 2;
        params.terrace_percent = 0;                     /* no snowy terraces: its catwalks are its own */
        params.overhead_percent = lerp_int(35, 25, t);
        params.finish_cols = WORKSHOP_EXIT_COLS;        /* the generator stops here; the final belt is laid in level_workshop.c */
    }
    if (theme == LEVEL_THEME_PASS) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(3, 4, t);          /* plain gaps; the crevasses (wider, bridged) are the pass's own pit */
        params.crevasse_weight = lerp_int(5, 7, t);
        params.step_weight = 5;
        params.block_weight = lerp_int(5, 6, t);        /* frozen rocks: cover from the wind, and from the snowballs */
        params.bar_weight = 3;                          /* overhangs, with icicles under them */
        params.block_present_percent = 30;              /* frost-covered gift boxes among the rocks */
        params.flat_min_cols = lerp_int(8, 6, t);
        params.flat_max_cols = lerp_int(15, 11, t);
        params.max_elevation_rows = 3;
        params.step_max_rows = 2;
        params.terrace_percent = 0;                     /* no snowy terraces: its ledges are its own */
        params.overhead_percent = lerp_int(40, 30, t);
        params.finish_cols = PASS_EXIT_COLS;            /* the generator stops here; the last run is laid in level_pass.c */
    }
    if (theme == LEVEL_THEME_SLIDE) {
        params.length_cols = SLIDE_MAP_COLS;            /* the run is not made of tiles: only how thick its obstacles are matters */
        params.pit_weight = 0;
        params.step_weight = 0;
        params.block_weight = 0;
        params.bar_weight = 0;
        params.overhead_percent = 0;
        params.terrace_percent = 0;
        params.slide_density_percent = lerp_int(80, 120, clampf(difficulty, 0.0f, 1.0f));
    }
    if (theme == LEVEL_THEME_WRECK) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(3, 4, t);          /* the bay's plain water gaps, and the hatches of a deck; the wide gaps with floes are the crevasses */
        params.crevasse_weight = lerp_int(4, 6, t);
        params.step_weight = 4;
        params.block_weight = lerp_int(5, 6, t);        /* cargo: crates and casks to hop over, some with treasure inside */
        params.bar_weight = 3;                          /* rails and low beams to duck under */
        params.block_present_percent = 35;              /* treasure chests among the cargo */
        params.flat_min_cols = lerp_int(8, 6, t);
        params.flat_max_cols = lerp_int(15, 11, t);
        params.max_elevation_rows = 3;
        params.step_max_rows = 2;
        params.terrace_percent = 0;                     /* no snowy terraces: the ship's decks are its own */
        params.overhead_percent = lerp_int(40, 30, t);
        params.finish_cols = WRECK_EXIT_COLS;           /* the generator stops here; the last run is marked in level_wreck.c */
    }
    if (theme == LEVEL_THEME_FORT) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(3, 5, t);          /* gaps between towers and the moat's plain gaps; the wide moats (floes, ledges, a drawbridge, a sliding block) are the crevasses */
        params.crevasse_weight = lerp_int(4, 6, t);
        params.step_weight = 4;
        params.block_weight = lerp_int(5, 6, t);        /* ice-block barricades and merlons: some are gift boxes frozen in */
        params.bar_weight = 3;                          /* snow walls and low lintels to duck under */
        params.block_present_percent = 30;
        params.flat_min_cols = lerp_int(8, 6, t);
        params.flat_max_cols = lerp_int(15, 11, t);
        params.max_elevation_rows = 3;
        params.step_max_rows = 2;
        params.terrace_percent = 0;                     /* no snowy terraces: the fort's walls are its own */
        params.overhead_percent = lerp_int(35, 25, t);
        params.finish_cols = FORT_EXIT_COLS;            /* the generator stops here; the last run is marked in level_fort.c */
    }
    if (theme == LEVEL_THEME_STABLES) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(3, 5, t);          /* open trapdoors to the feed cellar in the hall, the paddock's gaps (the zones shift them: level_stables.c) */
        params.thin_ice_weight = lerp_int(3, 4, t);     /* rotted floorboards in the hall (the zones keep them there): they fall CRUMBLE_SECONDS after the first step */
        params.pit_min_cols = STABLES_PIT_MIN_COLS;     /* every gap is wide enough to hang a ring over (the Golden Reins swing across them); the common clamp below keeps it a jump he can make */
        params.pit_max_cols = STABLES_PIT_MAX_COLS;
        params.step_weight = 4;
        params.block_weight = lerp_int(5, 6, t);        /* fences, troughs, feed bins and stall tops */
        params.bar_weight = lerp_int(3, 4, t);          /* rafter beams to duck under */
        params.block_present_percent = 30;              /* feed sacks and crates that break: coins inside */
        params.flat_min_cols = lerp_int(8, 6, t);
        params.flat_max_cols = lerp_int(16, 12, t);
        params.max_elevation_rows = 3;
        params.step_max_rows = 2;
        params.terrace_percent = 0;                     /* no snowy terraces: its lofts are its own */
        params.overhead_percent = lerp_int(40, 30, t);
        params.finish_cols = STABLES_EXIT_COLS;         /* the generator stops here; the last run is marked in level_stables.c */
    }
    if (theme == LEVEL_THEME_HOTSPRINGS) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.flat_min_cols = lerp_int(8, 6, t);       /* the springs lay their own walk (level_hotsprings.c): shorter flats bring its hazards and creatures closer */
        params.flat_max_cols = lerp_int(13, 10, t);
    }
    if (theme == LEVEL_THEME_FALLS) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(3, 4, t);          /* plain gaps of water: on the shelf and, over the rapids, between the slabs */
        params.crevasse_weight = lerp_int(5, 7, t);     /* the rapids' wide gaps: slabs, cracked plates (0.6 s), snow bridges and drifting floes */
        params.thin_ice_weight = lerp_int(4, 6, t);     /* cracked plates over the water: they fall 0.6 s after the first step (the ribs hold) */
        params.step_weight = 0;                         /* the floor changes only where the climb is laid in */
        params.step_max_rows = 1;                       /* (nonzero so that the climb's elevation holds: level_hazards.c) */
        params.block_weight = lerp_int(5, 6, t);        /* huts, sleds and boulders */
        params.bar_weight = lerp_int(3, 4, t);          /* drying racks and low beams to duck under */
        params.block_present_percent = 30;
        params.flat_min_cols = lerp_int(8, 6, t);
        params.flat_max_cols = lerp_int(15, 11, t);
        params.max_elevation_rows = 0;
        params.terrace_percent = 0;                     /* no snowy terraces: the cascade is its own */
        params.overhead_percent = lerp_int(35, 25, t);
        params.finish_cols = FALLS_EXIT_COLS;           /* the generator stops here; the last run is marked in level_falls.c */
    }
    if (theme == LEVEL_THEME_HALLS) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(3, 4, t);          /* open gaps in the polished floor */
        params.pit_min_cols = HALLS_PIT_MIN_COLS;
        params.pit_max_cols = HALLS_PIT_MAX_COLS;
        params.step_weight = 0;                         /* the floor changes only where the stairs are laid in */
        params.step_max_rows = 1;                       /* (nonzero so that the stairs' elevation holds: level_hazards.c) */
        params.block_weight = lerp_int(5, 6, t);        /* plinths and presents */
        params.bar_weight = lerp_int(3, 4, t);          /* low balconies to duck under */
        params.block_present_percent = 30;
        params.flat_min_cols = lerp_int(8, 6, t);
        params.flat_max_cols = lerp_int(15, 11, t);
        params.max_elevation_rows = HALLS_TERRACE_ROWS;
        params.terrace_percent = 0;                     /* no snowy terraces: its lofts are its own */
        params.overhead_percent = lerp_int(30, 24, t);
        params.finish_cols = HALLS_EXIT_COLS;           /* the generator stops here; the terrace is laid in level_halls.c */
    }
    if (theme == LEVEL_THEME_MINE) {
        const float t = clampf(difficulty, 0.0f, 1.0f);
        params.pit_weight = lerp_int(4, 6, t);          /* shaft gaps: bottomless, hidden in the dark until he is near; the rail run's are jump gaps */
        params.step_weight = 4;
        params.block_weight = lerp_int(5, 6, t);        /* boulders and crates */
        params.bar_weight = lerp_int(4, 5, t);          /* low beams: duck under them */
        params.thin_ice_weight = lerp_int(1, 2, t);     /* crumbling timber floors: they fall 0.6 s after he steps on them (the ribs hold); was 3..5, cut for the user, 2026-12-18: "fewer holes, too many" */
        params.block_present_percent = 25;              /* ore chests among the stones: coins */
        params.flat_min_cols = lerp_int(7, 6, t);
        params.flat_max_cols = lerp_int(14, 11, t);
        params.max_elevation_rows = 2;                  /* the tunnels are low; the cavern and the shaft are laid in on their own */
        params.step_max_rows = 2;
        params.terrace_percent = 0;                     /* no snowy terraces: its scaffolds are its own */
        params.overhead_percent = lerp_int(30, 22, t);
        params.finish_cols = MINE_EXIT_COLS;            /* the generator stops here; the surface bank is laid in level_mine.c */
    }
    if (theme == LEVEL_THEME_CLOCKTOWER) {
        params.tower_percent = lerp_int(80, 100, clampf(difficulty, 0.0f, 1.0f));     /* the tower is laid by level_clocktower.c: only how long it is and how thick its creatures */
        params.terrace_percent = 0;
    }
    if (theme == LEVEL_THEME_CATACOMBS || theme == LEVEL_THEME_CEMETERY) {
        const bool under = theme == LEVEL_THEME_CATACOMBS;
        params.length_cols = under ? FINALE_CATACOMB_COLS : FINALE_CEMETERY_COLS;       /* about a minute in the dark */
        params.pit_weight = 2;                          /* drops into black; open graves */
        params.pit_min_cols = 2;
        params.pit_max_cols = 3;
        params.step_weight = 3;
        params.step_max_rows = 1;
        params.max_elevation_rows = 2;
        params.block_weight = 2;                        /* old bricks and presents */
        params.block_present_percent = 30;
        params.bar_weight = under ? 2 : 0;              /* low arches to duck under: none in the open */
        params.flat_min_cols = 7;
        params.flat_max_cols = 12;
        params.overhead_percent = 0;
        params.terrace_percent = 0;
        params.finish_cols = FINALE_CHAMBER_COLS + 4;   /* the ground of the fight, and a step's room before it */
    }
    if (theme == LEVEL_THEME_SKY) {
        params.length_cols = SKY_LENGTH_COLS;       /* no ground, so none of the ground's numbers matter: only how long the sky is */
        params.pit_weight = 0;
        params.step_weight = 0;
        params.block_weight = 0;
        params.bar_weight = 0;
        params.overhead_percent = 0;
        params.terrace_percent = 0;
    }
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

    p->pit_max_cols = clampi(p->pit_max_cols, 1, level_limit_pit_cols() - (p->theme == LEVEL_THEME_PASS ? PASS_WIND_JUMP_LOSS_COLS : (p->theme == LEVEL_THEME_WRECK ? LIST_JUMP_LOSS_COLS : 0)));   /* (the pass's headwind shortens a jump) */
    p->pit_min_cols = clampi(p->pit_min_cols, 1, p->pit_max_cols);
    p->step_max_rows = clampi(p->step_max_rows, 0, level_limit_climb_rows());
    p->max_elevation_rows = clampi(p->max_elevation_rows, 0,
                                      MAX_ELEVATION_ROWS);
    p->block_max_rows = clampi(p->block_max_rows, 1,
                                  level_limit_climb_rows());
    p->block_max_cols = clampi(p->block_max_cols, 1, MAX_BLOCK_COLS);
    p->block_present_percent = clampi(p->block_present_percent, 0, 100);
    p->lava_field_weight = (p->theme == LEVEL_THEME_CAVE || p->theme == LEVEL_THEME_VILLAGE) ? clampi(p->lava_field_weight, 0, MAX_WEIGHT) : 0;   /* a cave thing, and the village's syrup falls */
    p->lava_gap_max_cols = clampi(p->lava_gap_max_cols, LAVA_GAP_FLOOR_COLS + 1, level_limit_pit_cols());   /* room to vary, and never a jump he cannot make */
    p->lava_gap_min_cols = clampi(p->lava_gap_min_cols, LAVA_GAP_FLOOR_COLS, p->lava_gap_max_cols - 1);   /* a double at the least */
    p->thin_ice_weight = (p->theme == LEVEL_THEME_LAKE || p->theme == LEVEL_THEME_MINE || p->theme == LEVEL_THEME_STABLES || p->theme == LEVEL_THEME_FALLS) ? clampi(p->thin_ice_weight, 0, MAX_WEIGHT) : 0;   /* a lake thing */
    p->crevasse_weight = (p->theme == LEVEL_THEME_PASS || p->theme == LEVEL_THEME_WRECK || p->theme == LEVEL_THEME_FORT || p->theme == LEVEL_THEME_FALLS) ? clampi(p->crevasse_weight, 0, MAX_WEIGHT) : 0;   /* a pass and wreck thing */
    p->slide_density_percent = p->theme == LEVEL_THEME_SLIDE ? clampi(p->slide_density_percent, 40, 220) : 0;   /* a slide thing */
    p->tower_percent = p->theme == LEVEL_THEME_CLOCKTOWER ? clampi(p->tower_percent, 0, 100) : 0;   /* a tower thing */
    p->lava_field_min_cols = clampi(p->lava_field_min_cols, level_limit_pit_cols() + 2, MAX_LAVA_FIELD_COLS);
    p->lava_field_max_cols = clampi(p->lava_field_max_cols, p->lava_field_min_cols, MAX_LAVA_FIELD_COLS);
    p->bar_max_cols = clampi(p->bar_max_cols, 1, MAX_BAR_COLS);
    p->bar_min_cols = clampi(p->bar_min_cols, 1, p->bar_max_cols);
    p->overhead_percent = clampi(p->overhead_percent, 0, 100);
    p->terrace_percent = clampi(p->terrace_percent, 0, 100);
    p->snowman_activate_percent = clampi(p->snowman_activate_percent, 0, 100);
    p->snowman_late_percent = clampi(p->snowman_late_percent, 0, 100);
    p->snowman_contact_percent = clampi(p->snowman_contact_percent, 0, 100);
    p->snowman_mirrored_percent = clampi(p->snowman_mirrored_percent, 0, 100);
}
