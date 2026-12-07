/*
 * sprite_goal.[ch] - The goal pole, its star and the three frames of its flag.
 */
#include "render/sprite_goal.h"

#include "core/config.h"

/* ---- Goal pole (16x16 tiles) -------------------------------------------- */
/* A candy-cane pole: two-tile stripes that run diagonally round it. */
BITMAP(k_goal_pole,
       "......KRRK......",
       "......KRWK......",
       "......KWWK......",
       "......KWRK......",
       "......KRRK......",
       "......KRWK......",
       "......KWWK......",
       "......KWRK......",
       "......KRRK......",
       "......KRWK......",
       "......KWWK......",
       "......KWRK......",
       "......KRRK......",
       "......KRWK......",
       "......KWWK......",
       "......KWRK......");

/* The top: a gold star above the pole. The flag is a separate, animated sprite
 * attached to the right of the pole at (10, 8). */
BITMAP(k_goal_top,
       ".......KK.......",
       "......KYYK......",
       ".....KYYYYK.....",
       "..KKKYYWYYKKK...",
       "..KYYYYWYYYYYK..",
       "...KYYYYYYYYK...",
       "....KyYYYYyK....",
       ".....KYKKYK.....",
       "......KRRK......",
       "......KRWK......",
       "......KWWK......",
       "......KWRK......",
       "......KRRK......",
       "......KRWK......",
       "......KWWK......",
       "......KWRK......");

/* Holly-green flag, three frames of it rippling in the night wind. */
BITMAP(k_flag_0,
       "KKKKK.",
       "GGGGGK",
       "GGGGKK",
       "GGGKK.",
       "KKKK..");

BITMAP(k_flag_1,
       "KKKKKK",
       "GGGGGK",
       "GGGGGK",
       "GGGGK.",
       "KKKK..");

BITMAP(k_flag_2,
       "KKKK..",
       "GGGGK.",
       "GGGGGK",
       "GGGGKK",
       "KKKK..");

void goal_sprites_define(SpriteDef *defs)
{
    defs[SPRITE_GOAL_TOP] = (SpriteDef)SINGLE(k_goal_top, TILE_SIZE, TILE_SIZE);
    defs[SPRITE_GOAL_POLE] = (SpriteDef)SINGLE(k_goal_pole, TILE_SIZE, TILE_SIZE);
    defs[SPRITE_GOAL_FLAG_0] = (SpriteDef)SINGLE(k_flag_0, 6, 5);
    defs[SPRITE_GOAL_FLAG_0 + 1] = (SpriteDef)SINGLE(k_flag_1, 6, 5);
    defs[SPRITE_GOAL_FLAG_0 + 2] = (SpriteDef)SINGLE(k_flag_2, 6, 5);
}
