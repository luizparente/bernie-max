/*
 * level_builder.[ch] - What the level generator builds with: the Builder (map,
 *   parameters, its own random stream, the column it has reached) and the layout
 *   constants every part of the generator shares.
 */
#ifndef BERNIE_LEVEL_BUILDER_H
#define BERNIE_LEVEL_BUILDER_H

#include "world/levelgen.h"

#define LEVEL_ROWS          (SCREEN_H / TILE_SIZE)

#define BASE_SURFACE_ROW    (LEVEL_ROWS - 2)    /* first ground row at rest */

#define MAX_ELEVATION_ROWS  3       /* keeps hazards and the pole on screen */

#define SPAWN_COL           3

#define MAX_LAVA_FIELD_COLS 40      /* the longest a wide lava pit may be */

#define BIG_ROCK_MIN_COLS   5       /* the lake's big rock (a floating slab of stone, level_floaters.h): this wide at the least... */
#define BIG_ROCK_MAX_COLS   8       /* ...and at the most, */
#define BIG_ROCK_ROWS       2       /* and this many rows thick: a sealion sleeps on top */

typedef struct Builder {
    TileMap *map;
    const LevelParams *params;
    Rng rng;
    int col;            /* next column to fill */
    int elevation;      /* ground height above the base floor, in tiles */
    WorkshopLayout layout;      /* the workshop's: where its hall has been laid (the zones read it while the floor is built) */
    PassLayout pass_layout;     /* Blizzard Pass's: where its slope and graveyard have been laid (the zones read it while the floor is built) */
    WreckLayout wreck_layout;   /* the Icebound Wreck's: where its gangway and hold have been laid (the zones read it while the floor is built) */
    FallsLayout falls_layout;   /* Arctic Falls': where its climb has been laid (the zones read it while the floor is built) */
    FortLayout fort_layout;     /* the Snow Fort's: where its maze and keep have been laid (the zones read it while the floor is built) */
    StablesLayout stables_layout;   /* Reindeer Stables': where its hayloft has been laid (the zones read it while the floor is built) */
    HallsLayout halls_layout;   /* the Snow Queen's Halls': the set pieces laid so far */
    MineLayout mine_layout;     /* Abandoned Mine's: where its rail run, cavern and shaft have been laid (the zones read it while the floor is built) */
} Builder;

int surface_row(const Builder *b);

void put_ground_column(Builder *b, int col);

/*
 * Slabs `width` wide of `tile` across a gap of `cols` columns, at the floor's level: each after a gap of `gap_min`..`gap_max` columns (the first from the near bank), until what is left to the far
 * bank is a jump he can make (the widest gap is `gap_max`, and never more than level_limit_pit_cols() - `jump_loss`: what the wind or the list takes off a jump); never a single column left at the
 * end (the lava fields' rule). The pass's floes and ledges, and the wreck's floes, plates and barrels.
 */
void emit_slabs(Builder *b, int cols, TileType tile, int width, int gap_min, int gap_max, int jump_loss);

#endif /* BERNIE_LEVEL_BUILDER_H */
