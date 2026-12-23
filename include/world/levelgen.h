/*
 * levelgen.h - Random level generator.
 *
 * A level is a pure function of a seed and a LevelParams: the same pair always
 * builds the same level, a different seed builds a different one, and every
 * level has exactly `length_cols` columns, whatever the parameters.
 *
 * Shape: a flat run-in, then an endless alternation of one hazard and a stretch
 * of flat ground to land and recover on, and finally a flat run to the goal
 * pole. Hazards are
 *   pit    a gap in the floor; falling in is death
 *   step   the floor rises or drops by a few tiles
 *   block  a mesa of bricks or breakable presents to jump over (or punch)
 *   bar    a low bar of bricks: duck and walk under it, or jump on top
 * and longer flat stretches may carry floating bricks and presents to bump.
 * Candy canes are then planted on open flat ground every now and then, from a
 * random stream of their own, so they never change the shape of a level. So is
 * the golden boomerang: exactly one lies stuck on a snowman's platform, right
 * beside the snowman, somewhere between 10% and 30% of the way through the
 * level; it is always there (a terrace is added if chance gave no snowman in
 * that stretch).
 *
 * Every size is limited by what Bernie's jump can do (see the limits below,
 * which are derived from tuning.h), so no parameter setting can produce a
 * level that cannot be finished. Parameters only decide how demanding it is.
 */
#ifndef BERNIE_LEVELGEN_H
#define BERNIE_LEVELGEN_H

#include <stdbool.h>
#include <stdint.h>

#include "items/boomerang.h"
#include "items/candycane.h"
#include "items/fire_lantern.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/grunt.h"
#include "npc/sniper.h"
#include "npc/crusher.h"
#include "npc/tank.h"
#include "npc/villager.h"
#include "world/spikes.h"
#include "world/spring.h"
#include "npc/bird.h"
#include "npc/gull.h"
#include "npc/sealion.h"
#include "npc/penguin.h"
#include "core/geometry.h"
#include "world/finale.h"
#include "npc/snowman.h"
#include "world/tilemap.h"
#include "world/tree.h"
#include "world/mine.h"
#include "world/stables.h"
#include "world/pass.h"
#include "world/slide_course.h"
#include "world/wreck.h"
#include "world/falls.h"
#include "world/clocktower.h"
#include "world/hotsprings.h"
#include "world/halls.h"
#include "world/fort.h"
#include "world/workshop.h"

/* Height of the goal pole above the ground, in tiles. */
#define LEVEL_GOAL_POLE_ROWS 5

/* What a level is made of: the snowy forest the game began with, or the cave (brown rock, lava in the pits, no snow). */
typedef enum LevelTheme {
    LEVEL_THEME_FOREST = 0,
    LEVEL_THEME_CAVE,
    LEVEL_THEME_LAKE,           /* Glimmer Lake: a frozen lake by day (level_lake.h) */
    LEVEL_THEME_SKY,            /* Aurora Ridge: no ground at all, he flies the red biplane (level_sky.h, plane.h) */
    LEVEL_THEME_VILLAGE,        /* Gingerbread Village: a candy hamlet that darkens toward the Baron's foundry (level_village.h) */
    LEVEL_THEME_WORKSHOP,       /* the Elf Workshop: Santa's toy factory, taken over by the Baron's wind-up army (level_workshop.h) */
    LEVEL_THEME_PASS,           /* Blizzard Pass: a moonlit mountain pass, a headwind and a skeleton garrison (level_pass.h) */
    LEVEL_THEME_SLIDE,          /* Glacier Slide: no walking, a sledge down a snow mountain (level_slide.h, slide_course.h, game_slide.h) */
    LEVEL_THEME_WRECK,          /* Icebound Wreck: a pirate galleon frozen into a bay at a crooked angle, at dawn (level_wreck.h) */
    LEVEL_THEME_MINE,           /* Abandoned Mine: a dark, forgotten mine; he sees only a short way round him (level_mine.h) */
    LEVEL_THEME_FORT,           /* Snow Fort: the Sugar Plum Baron's fortress of packed snow and ice, at twilight (level_fort.h) */
    LEVEL_THEME_STABLES,        /* Reindeer Stables: a lantern-lit timber stable at the edge of the Pole: yard, stall hall, hayloft and paddock (level_stables.h) */
    LEVEL_THEME_FALLS,          /* Arctic Falls: a frozen river, a tiered waterfall, a fishing camp and the rapids above it (level_falls.h) */
    LEVEL_THEME_CLOCKTOWER,     /* the Clocktower: brass gears, pendulums and clock hands inside the great tower (clocktower.h) */
    LEVEL_THEME_HOTSPRINGS,     /* the Hot Springs: steam, jade pools and geysers in a warm valley (hotsprings.h) */
    LEVEL_THEME_HALLS,          /* the Snow Queen's Halls: a mirrored palace of ice (halls.h) */
    LEVEL_THEME_CATACOMBS,      /* the Secret Catacombs under them: dark stone, and Santa's cage at the end (finale.h) */
    LEVEL_THEME_CEMETERY        /* the Cold Cemetery, the last stage (finale.h) */
} LevelTheme;

/* Where the village's parts stand, in columns (all 0 outside a village): what the renderer, the enemies and the boss read. */
typedef struct VillageLayout {
    int tunnel_first;           /* the Licorice Underpass: the first column of its roof... */
    int tunnel_last;            /* ...and the last */
    int falls_first;            /* Syrup Falls begins (its landing on the base street) */
    int gate_first;             /* the foundry's gate (a steaming corridor) begins... */
    int arena_first;            /* ...and the boss arena after it, to the end of the level */
} VillageLayout;

typedef struct LevelParams {
    LevelTheme theme;           /* what it is made of (zero: the forest) */

    /* Layout. */
    int length_cols;            /* total width in tiles; same at any difficulty */
    int start_cols;             /* flat run-in at the start */
    int finish_cols;            /* flat run-up before the goal */

    /* Pacing: flat ground after every hazard, in tiles. */
    int flat_min_cols;
    int flat_max_cols;

    /* How often each hazard is picked, relative to the others (0 = never). */
    int pit_weight;
    int step_weight;
    int block_weight;
    int bar_weight;

    /* Hazard sizes. */
    int pit_min_cols;
    int pit_max_cols;
    int step_max_rows;          /* biggest rise; 0 gives perfectly flat ground */
    int max_elevation_rows;     /* how high above the base floor it may climb */
    int block_max_rows;
    int block_max_cols;
    int block_present_percent;  /* share of blocks that are breakable presents */
    int bar_min_cols;
    int bar_max_cols;

    /*
     * The cave's wide lava fields (weight 0 elsewhere): a pit longer than any jump, nothing in it but lava and, to cross
     * it, double brick stones (LAVA_STONE_COLS wide) one row above the floor with `lava_gap_min_cols`..`lava_gap_max_cols`
     * empty columns between one and the next (and the bank): never fewer than LAVA_GAP_FLOOR_COLS = 2, a double too.
     * No presents: nothing breakable stands in the way across.
     */
    int lava_field_weight;
    int lava_field_min_cols;
    int lava_field_max_cols;
    int lava_gap_min_cols;
    int lava_gap_max_cols;

    /*
     * The lake's own hazard (weight 0 elsewhere): a patch of thin ice over the water, `pit_min_cols`..`pit_max_cols` wide (a hole he can
     * jump once it has broken). The lake has no other: its floor is flat ice, and its stones float (level_floaters.h).
     */
    int thin_ice_weight;

    /* Blizzard Pass's crevasses (weight 0 elsewhere): a cut in the floor wider than any jump, `pit_*`-independent: PASS_CREVASSE_MIN_COLS..MAX, crossed by a rope bridge, ice floes or crumbling ledges. The Icebound Wreck's water gaps of the bay (WRECK_FLOE_MIN_COLS..MAX) are the same hazard: crossed on floes, cracked plates or floating barrels. */
    int crevasse_weight;

    /* Chance that a long flat stretch carries floating bricks and presents. */
    int overhead_percent;

    /*
     * Chance that a flat, clear stretch long enough for one grows a terrace: a
     * snowy ledge hung TERRACE_ROWS_ABOVE tiles over the path with a wooden
     * ladder up to it, and sometimes a second ledge above that.
     */
    int terrace_percent;

    /* Snowmen on the terraces, decided once for each when it is made: the chance
     * that it is one that wakes when Bernie comes within its range (the rest
     * sleep, unless drawn as late risers, see below), the chance that a sleeper
     * is a late riser, and the chance that a late riser wakes when he touches it
     * instead of SNOWMAN_LATE_DELAY seconds after he crosses it (never both),
     * and that it starts out looking left. */
    int snowman_activate_percent;
    int snowman_late_percent;       /* of the ones that sleep: they wake after Bernie passes */
    int snowman_contact_percent;    /* of those: they wake when he touches them, no timer */
    int snowman_mirrored_percent;

    /* Glacier Slide (zero elsewhere): how thick its obstacles are, in percent of the base (the stage's difficulty sets it). */
    int slide_density_percent;
    int tower_percent;          /* the Clocktower: how thick its creatures are, percent */
} LevelParams;

/*
 * The parameters for a difficulty from 0 (gentle) to 1 (demanding); values
 * outside the range are clamped. Only the demands change: the length is always
 * LEVEL_LENGTH_COLS.
 */
LevelParams level_params_for_difficulty(float difficulty);

/* The same for a theme's levels: the forest's are the above; the cave has more pits (full of lava), no terraces. */
LevelParams level_params_for_theme(LevelTheme theme, float difficulty);

/*
 * Forces every field into its legal range: the physical limits below, sane
 * bounds on the layout, and min <= max. level_generate() does this itself, so
 * hand-edited parameters can never break a level; call it directly to see what
 * a set of parameters really means.
 */
void level_params_sanitize(LevelParams *params);

/* What Bernie's jump allows, derived from tuning.h. All in tiles. */
int level_limit_pit_cols(void);         /* widest pit he can clear */
int level_limit_climb_rows(void);       /* tallest step or block he can jump onto */
int level_limit_recovery_cols(void);    /* flat needed to land and steady himself */

typedef struct Level {
    LevelTheme theme;           /* what it is made of (the params' theme) */
    TileMap map;
    CaneField canes;            /* candy canes planted in the snow */
    BoomerangPickup boomerang;  /* the golden boomerang, 10%-30% of the way through */
    BatField bats;              /* a cave: bats hanging from the roof */
    BurrowerField burrowers;    /* a cave: worms lying in the floor */
    GullField gulls;            /* the lake: seagulls in the sky */
    VillagerField villagers;    /* the village: trapped gingerbread folk, frozen in icing */
    SpringField springs;        /* the village's gumdrop springs (spring.h) */
    SpikeField spikes;          /* ...and its rock-candy spikes (spikes.h) */
    Tank tank;                  /* the village's boss, waiting in the arena */
    CrusherField crushers;      /* the village: Candy Cane Crushers on the banks of the syrup falls */
    SniperField snipers;        /* the village: Icing Snipers on the roofs and ledges */
    GruntField grunts;          /* the village: Gumdrop Grunts on the street */
    BirdField birds;            /* Aurora Ridge: the evil birds, each a place in the sky until the screen reaches it */
    SealionField sealions;      /* the lake: sealions asleep on the rocks and in wait under the thin ice */
    FireLanternPickup lantern;        /* the Fire Lantern, in a cave: the same stretch of the level */
    TreeField trees;            /* pine trees standing on the ground */
    PenguinField penguins;         /* evil penguins on the flat ground */
    SnowmanField snowmen;       /* one on top of every terrace platform */
    VillageLayout village;      /* Gingerbread Village: where its tunnel, gate and arena are */
    Workshop workshop;          /* the Elf Workshop: its layout, belts, machines and creatures (workshop.h) */
    Pass pass;                  /* Blizzard Pass: its layout, wind, snowballs, creatures and scenery (pass.h) */
    SlideCourse *slide;         /* Glacier Slide: the mountain, a single allocation (NULL elsewhere; level_free releases it, a game takes it over) */
    Wreck wreck;                /* the Icebound Wreck: its layout, list, barrels, creatures, and scenery (wreck.h) */
    Mine mine;                  /* Abandoned Mine: its layout, lights, machines, creatures and scenery (mine.h) */
    Falls falls;                /* Arctic Falls: its layout, creatures, machines and scenery (falls.h) */
    Clocktower clocktower;      /* the Clocktower: its layout, creatures, works and scenery (clocktower.h) */
    Hotsprings hotsprings;      /* the Hot Springs: the same for stage 15 (hotsprings.h) */
    Halls halls;                /* the Snow Queen's Halls: its layout, creatures, machines and mirrors (halls.h) */
    Finale finale;              /* the catacombs' and the cemetery's: its furniture, creatures and script (finale.h) */
    Fort fort;                  /* the Snow Fort: its layout, creatures, machines and scenery (fort.h) */
    Stables stables;            /* Reindeer Stables: its layout, creatures, hazards and scenery (stables.h) */
    Vec2 spawn;                 /* where Bernie's feet start (the sky: where the plane's middle starts) */
    int goal_col;               /* column of the goal pole (the sky: of the finish gate) */
    int goal_row;               /* first ground row under it (the sky: the row the gate is centred on) */
} Level;

/*
 * Builds the level for `seed` into `level` (sanitising a copy of `params`
 * first). Returns false only when memory runs out; `level` then owns nothing.
 */
bool level_generate(Level *level, const LevelParams *params, uint32_t seed);
void level_free(Level *level);

/* The seed of the level that follows the one built from `seed`. */
uint32_t level_next_seed(uint32_t seed);

#endif /* BERNIE_LEVELGEN_H */
