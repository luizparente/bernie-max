/*
 * sprites.h - Pixel art, authored as ASCII bitmaps or painted by small
 * routines in sprites.c and packed into a single texture atlas at start-up
 * (no asset files to ship).
 */
#ifndef BERNIE_SPRITES_H
#define BERNIE_SPRITES_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/backdrop_cave.h"
#include "render/backdrop_falls.h"
#include "render/backdrop_halls.h"
#include "render/backdrop_lake.h"
#include "render/backdrop_pass.h"
#include "render/backdrop_wreck.h"
#include "render/backdrop_fort.h"
#include "render/backdrop_hotsprings.h"
#include "render/backdrop_stables.h"
#include "render/backdrop_mine.h"
#include "render/backdrop_village.h"
#include "render/backdrop_workshop.h"
#include "render/backdrop_clocktower.h"
#include "render/backdrop_sky.h"
#include "render/backdrop_slide.h"
#include "render/lighting.h"
#include "render/room_art.h"
#include "player/outfit.h"
#include "player/player_frames.h"
#include "core/tuning.h"
#include "presentation/tilestyle.h"

enum {
    CANE_TILT_VARIANTS = 11,    /* -15..+15 degrees: see CANE_TILT_STEP_DEGREES */
    SLASH_VARIANTS = 15,        /* the sword's blade, one sprite per 15 degrees... */
    SLASH_FIRST_DEGREES = -150, /* ...from raised behind him (-90 is straight up) */
    SLASH_STEP_DEGREES = 15,    /* ...to swung down in front (+60), y pointing down */
    SLASH_SIZE = 40,            /* square sprites with the hand in the middle */
    BOOMERANG_SPIN_FRAMES = 16, /* the golden boomerang turned a sixteenth of a turn... */
    BOOMERANG_SPIN_SIZE = 19,   /* ...in square sprites with its middle in the middle */
    BOOMERANG_TILT_VARIANTS = 5,        /* stuck in the snow, leaning -10..+10 degrees */
    BOOMERANG_TILT_STEP_DEGREES = 5,
    BOOMERANG_STAND_W = 25,     /* ...in a sprite with its foot in the middle column */
    BOOMERANG_STAND_H = 26,
    COIN_SPIN_FRAMES = 16,      /* a gold coin turning about its upright axis, a full turn */
    COIN_SPRITE_SIZE = 11,      /* ...in square sprites: half of Bernie's height */
    PENGUIN_FRAMES = 4,         /* stand, two waddle steps, thrown or dazed */
    PENGUIN_PAD_X = 3,          /* a penguin sprite reaches this far past its box */
    PENGUIN_PAD_Y = 1,          /* ...sideways and up (a beak, a flipper, the outline) */
    FLAG_FRAMES = 3,
    SHADOW_SIZES = 3,
    PUFF_SIZES = 4,             /* 3, 5, 7 and 9 pixels across */
    CAVE_CEILING_LOOKS = 4,     /* the roof's lower row: four patterns of stalactites */
    CAVE_CRACK_LOOKS = 3,       /* the glowing cracks in the rock: three shapes */
    CAVE_CRACK_ONE_IN = 7,      /* one tile in this many has one */
    LAKE_ICE_LOOKS = 4,         /* the lake's ice floor: four patterns of glassy ice */
    LAKE_ROCK_LOOKS = 3,        /* the frozen rocks: three facetings */
    VILLAGE_GROUND_LOOKS = 4,   /* the village's gingerbread ground, under its icing: four patterns */
    VILLAGE_BLOCK_LOOKS = 3,    /* the gingerbread blocks: a red, a green and a yellow gumdrop */
    VILLAGE_GLASS_LOOKS = 3,    /* sugar glass: amber, ruby and mint */
    VILLAGE_WAFFLE_PIECES = 3,  /* a waffle ledge: a left end, a middle, a right end */
    VILLAGE_ROPE_PIECES = 3,    /* a licorice rope: two stretches, then its top */
    WORKSHOP_FLOOR_LOOKS = 4,   /* the workshop's plank floor: four patterns */
    WORKSHOP_BLOCK_LOOKS = 3,   /* toy-block crates: cherry, teal and yellow */
    WORKSHOP_GIFT_LOOKS = 3,    /* wrapped gift boxes */
    WORKSHOP_GRATE_PIECES = 3,  /* an iron catwalk: a left end, a middle, a right end */
    WORKSHOP_PIPE_PIECES = 3,   /* a brass pipe ladder: two stretches, then its top */
    PASS_ICEWALL_PIECES = 3,    /* Blizzard Pass's climbable ice wall: two stretches, then its snow-capped top */
    WRECK_DECK_LOOKS = 3,       /* the wreck's glazed deck planks: three patterns */
    WRECK_HULL_LOOKS = 3,       /* the planks of its hull under the deck: three patterns */
    WRECK_CRATE_LOOKS = 2,      /* cargo crates: two stencils */
    WRECK_CHEST_LOOKS = 2,      /* treasure chests: a brass-bound one and an iron-bound one */
    WRECK_SPAR_PIECES = 3,      /* a yardarm or a floating barrel: a left end, a middle, a right end */
    WRECK_NET_PIECES = 3,       /* a frozen rope net: two stretches, then its top */
    FORT_TOP_LOOKS = 3,         /* the Snow Fort's walkway, inner wall and ice-glazed rampart: three patterns each (a look * 4 + edge flags) */
    FORT_BLOCK_LOOKS = 2,       /* its ice-block masonry: two patterns (each with and without a cap of snow) */
    FORT_CRACKED_LOOKS = 2,     /* its cracked snow-brick wall: two patterns */
    FORT_PLANK_PIECES = 3,      /* its plank walkway: a left end, a middle, a right end */
    STABLES_FLOOR_LOOKS = 3,    /* the stables' timber floor under its straw, and the dark timber under it: three patterns each */
    STABLES_BALE_LOOKS = 2,     /* hay-bale blocks: two ways of binding */
    STABLES_BOARD_PIECES = 3,   /* a loft board: a left end, a middle, a right end */
    STABLES_LAMP_W = 80,        /* the foreground lamp post: its picture (the post stands STABLES_LAMP_POST_X from the left, its plinth on row STABLES_LAMP_GROUND) */
    STABLES_LAMP_H = 120,
    STABLES_LAMP_POST_X = 20,
    STABLES_LAMP_GROUND = 116,
    STABLES_LAMP_TALL = 92,
    PASS_BRANCH_PIECES = 3,     /* a snow-covered dead-tree branch: a left end, a middle, a right end */
    SLIDE_STONE_LOOKS = 4, SLIDE_ROCK_LOOKS = 3, SLIDE_ROCK_SIZES = 4, SLIDE_ICE_LOOKS = 3, SLIDE_SNOWMAN_LOOKS = 3, SLIDE_HATS = 3,   /* Glacier Slide's obstacles (sprite_slide.c) */
    SEATED_RIDERS = 2, SEATED_LOOKS = 6, SEATED_TILTS = 19,   /* Bernie and Claire sitting on the sledge (sprite_seated.c): rider, look, tilt */
    MINE_PLANK_PIECES = 3,      /* Abandoned Mine's scaffold board: a left end, a middle, a right end */
    MINE_TIMBER_LOOKS = 2,      /* crumbling timber floor: two patterns */
    MINE_CHEST_LOOKS = 2,       /* an ore chest set in gold-cracked rock: two patterns */
    FALLS_LEDGE_PIECES = 3,     /* Arctic Falls' ice ledge: a left end, a stretch, a right end */
    CLOCK_FLOOR_LOOKS = 5,      /* the Clocktower's brass floor plate (a look * 4 + edge flags): three plain, a numeral stencil, a chalk mark */
    CLOCK_DEEP_LOOKS = 3,       /* the girder work under it */
    CLOCK_BLOCK_LOOKS = 3,      /* engraved brass blocks (each with and without a lit lid) */
    CLOCK_SHELF_PIECES = 3,     /* a catwalk: a left end, a middle, a right end */
    CLOCK_LADDER_PIECES = 3,    /* a chain ladder: two stretches, then its top */
    CLOCK_WALL_LOOKS = 2,       /* the tower's panelled wall */
    HOT_TILE_LOOKS = 3,         /* the Hot Springs' stone tiles: three patterns each (a look * 4 + edge flags) */
    HOT_BLOCK_LOOKS = 2,        /* its bathhouse masonry: two carvings (each with and without moss) */
    HOT_PIECES = 3,             /* its deck and its bamboo ledge: a left end, a stretch, a right end */
    HALLS_FLOOR_LOOKS = 4, HALLS_BLOCK_LOOKS = 2, HALLS_LEDGE_PIECES = 3, HALLS_CASKET_LOOKS = 2,     /* the Snow Queen's Halls' tiles (sprite_halls_tiles.c) */
    CATACOMB_TILE_LOOKS = 3, CEMETERY_TILE_LOOKS = 3,     /* the finale's ground */
    CLAIRE_FRAMES = 32,         /* Claire's drawn poses (sprite_claire.c) */
    BARNEY_FRAMES = 20,         /* Barney's (sprite_barney.h) */
    VILLAGE_IRON_LOOKS = 2,     /* the foundry's iron: two looks, each with its lower row lit by the embers */

    TILE_EDGE_LEFT = 1,         /* flags: the neighbour on that side is open */
    TILE_EDGE_RIGHT = 2,
    BRICK_SNOWY = 2,            /* flags added to a brick variant */
    BRICK_ICICLES = 4
};

/* The two sides a hat (player/outfit.h) is drawn from; its box, and where in it the corner of his head is (sprite_hat.h). */
typedef enum HatView { HAT_SIDE, HAT_BACK, HAT_VIEWS } HatView;
enum { HAT_W = 30, HAT_H = 22, HAT_HEAD_X = 8, HAT_HEAD_Y = 10 };

typedef enum SpriteId {
    /* Bernie's frames come first, in PlayerFrame order (player_frames.h). */
    SPRITE_PLAYER_0 = 0,

    /*
     * Terrain. Tiles come in variants (picked per cell by the renderer, so the
     * ground is not a wallpaper) and with their open sides rounded off or
     * shaded. Index a range with tile_variant * 4 + TILE_EDGE_* flags.
     */
    SPRITE_TILE_SNOW_0 = PF_COUNT,  /* snow-capped; used unless ground lies above */
    SPRITE_TILE_EARTH_0 = SPRITE_TILE_SNOW_0 + GROUND_VARIANTS * 4,
    SPRITE_TILE_BRICK_0 = SPRITE_TILE_EARTH_0 + GROUND_VARIANTS * 4,
    SPRITE_TILE_PRESENT_0 = SPRITE_TILE_BRICK_0 + BRICK_VARIANTS * 4,

    /* A wooden ladder: LADDER_VARIANTS stretches of it, then its top (the tile
     * whose rails end, with snow on the tips). */
    SPRITE_TILE_LADDER_0 = SPRITE_TILE_PRESENT_0 + PRESENT_VARIANTS,
    SPRITE_TILE_LADDER_TOP = SPRITE_TILE_LADDER_0 + LADDER_VARIANTS,

    SPRITE_GOAL_TOP,
                                /* a star above the pole; the flag is below */
    SPRITE_GOAL_POLE,           /* a plain stretch of the pole */
    SPRITE_GOAL_FLAG_0,         /* three frames of the flag waving */

    SPRITE_SNOWBALL = SPRITE_GOAL_FLAG_0 + FLAG_FRAMES,
    SPRITE_BURST_0,
    SPRITE_BURST_1,

    /* Candy canes, all painted from one candy-stripe path (see sprites.c). */
    SPRITE_CANE_STAND_0,        /* planted in the snow: CANE_TILT_VARIANTS sprites, */
                                /* leaning from -15 to +15 degrees in 3 degree steps */
    SPRITE_CANE_CARRY = SPRITE_CANE_STAND_0 + CANE_TILT_VARIANTS,          /* in his hand, pointing up and forward */
    SPRITE_CANE_BACK,           /* in his hand, wound back, pointing up and back */
    SPRITE_CANE_SWING,          /* in his hand, held out forward as a sword */
    SPRITE_CANE_SPIN,           /* thrown, tumbling (turned in quarter turns) */
    SPRITE_CANE_BITS,           /* a straight length of cane: what pieces are cut from */
    SPRITE_CANE_SLASH_0,        /* the sword mid-strike: SLASH_VARIANTS angles, */
    SPRITE_CANE_SLASH_LAST = SPRITE_CANE_SLASH_0 + SLASH_VARIANTS - 1,

    /* The golden boomerang: turning (clockwise, a step each), and stuck in the snow. */
    SPRITE_BOOMERANG_SPIN_0,
    SPRITE_BOOMERANG_SPIN_LAST = SPRITE_BOOMERANG_SPIN_0 + BOOMERANG_SPIN_FRAMES - 1,
    SPRITE_BOOMERANG_STAND_0,
    SPRITE_BOOMERANG_STAND_LAST = SPRITE_BOOMERANG_STAND_0 + BOOMERANG_TILT_VARIANTS - 1,

    /* A gold coin, seen from a little in front as it spins: the face, then turning
     * edge-on (a milled rim with thickness) and round to its back. A full turn. */
    SPRITE_COIN_0,
    SPRITE_COIN_LAST = SPRITE_COIN_0 + COIN_SPIN_FRAMES - 1,

    /* Evil penguins: PENGUIN_SIZES heights, PENGUIN_FRAMES frames each, painted
     * for their box (never scaled), facing right. */
    SPRITE_PENGUIN_0,
    SPRITE_PENGUIN_LAST = SPRITE_PENGUIN_0 + PENGUIN_SIZES * PENGUIN_FRAMES - 1,

    /* Snowy pines: TREE_SIZES heights, TREE_LOOKS snow patterns each. */
    SPRITE_TREE_0,
    SPRITE_TREE_LAST = SPRITE_TREE_0 + TREE_SIZES * TREE_LOOKS - 1,

    /* Snowmen come in parts, put together every frame (see render.c): the
     * bottom ball at each crouch, the head with each face, the hat, and the
     * balls they pack and throw, small to large. Arms, eyes and scarves are
     * drawn on top, pixel by pixel. All face right. */
    SPRITE_SNOWMAN_BODY_0,
    SPRITE_SNOWMAN_BODY_LAST = SPRITE_SNOWMAN_BODY_0 + SNOWMAN_SQUASH_LEVELS - 1,
    SPRITE_SNOWMAN_HEAD_FRIENDLY,
    SPRITE_SNOWMAN_HEAD_EVIL,
    SPRITE_SNOWMAN_HEAD_ROAR,
    SPRITE_SNOWMAN_HAT,
    SPRITE_SNOWMAN_BALL_0,
    SPRITE_SNOWMAN_BALL_LAST = SPRITE_SNOWMAN_BALL_0 + SNOWMAN_BALL_SIZES - 1,

    SPRITE_SHADOW_0,            /* a blob shadow: large, medium, small */
    SPRITE_PUFF_0 = SPRITE_SHADOW_0 + SHADOW_SIZES,    /* dust balls, small to large */

    /* The cave's rock (sprite_cave_tiles.c): the floor's top and the deep rock, indexed like the snow and earth
     * (look * 4 + TILE_EDGE_* flags), and the roof's lower row with its stalactites. */
    SPRITE_CAVE_TOP_0 = SPRITE_PUFF_0 + PUFF_SIZES,
    SPRITE_CAVE_ROCK_0 = SPRITE_CAVE_TOP_0 + GROUND_VARIANTS * 4,
    SPRITE_CAVE_CEILING_0 = SPRITE_CAVE_ROCK_0 + GROUND_VARIANTS * 4,

    SPRITE_CAVE_CRACK_0 = SPRITE_CAVE_CEILING_0 + CAVE_CEILING_LOOKS,     /* glowing cracks, laid over the rock */

    /* The lake's tiles (sprite_lake_tiles.c): ice floor top and the deep ice under it (look * 4 + TILE_EDGE_* flags; thin ice is the same
     * ice, its cracks are drawn over it), and the frozen rocks' top (snow-capped) and body. */
    SPRITE_LAKE_ICE_0 = SPRITE_CAVE_CRACK_0 + CAVE_CRACK_LOOKS,
    SPRITE_LAKE_DEEP_0 = SPRITE_LAKE_ICE_0 + LAKE_ICE_LOOKS * 4,
    SPRITE_LAKE_ROCK_TOP_0 = SPRITE_LAKE_DEEP_0 + LAKE_ICE_LOOKS * 4,
    SPRITE_LAKE_ROCK_0 = SPRITE_LAKE_ROCK_TOP_0 + LAKE_ROCK_LOOKS,

    /* The Icy Sword (sprite_icy_sword.c): the same slots as the cane's planted, carried, wound back, held out and slash sprites. */
    SPRITE_ICY_STAND_0 = SPRITE_LAKE_ROCK_0 + LAKE_ROCK_LOOKS,             /* planted: CANE_TILT_VARIANTS leans */
    SPRITE_ICY_CARRY = SPRITE_ICY_STAND_0 + CANE_TILT_VARIANTS,
    SPRITE_ICY_BACK,
    SPRITE_ICY_SWING,
    SPRITE_ICY_SLASH_0,                                                    /* mid-strike: SLASH_VARIANTS angles */

    /* The penguins frozen by the Icy Sword: each frame of each size again, its own pixels gone ice blue (render/frost.h). */
    SPRITE_PENGUIN_FROZEN_0 = SPRITE_ICY_SLASH_0 + SLASH_VARIANTS,

    /* The red biplane (sprite_biplane.c): at the end of Glimmer Lake and flown in Aurora Ridge, one sprite for each tilt of the nose (plane.h): index
     * 0 is the steepest dive, PLANE_PITCH_STEPS the level one, the last the steepest climb. */
    SPRITE_BIPLANE_0 = SPRITE_PENGUIN_FROZEN_0 + PENGUIN_SIZES * PENGUIN_FRAMES,
    SPRITE_BIPLANE_LAST = SPRITE_BIPLANE_0 + 2 * PLANE_PITCH_STEPS,

    /* Bernie's head alone, for the cockpit (sprite_bernie.c): eyes open, eyes shut. */
    SPRITE_BERNIE_HEAD = SPRITE_BIPLANE_LAST + 1,
    SPRITE_BERNIE_HEAD_BLINK,

    /* Gingerbread Village's tiles (sprite_village_tiles.c): the ground under its icing and the dough under that (look * 4 + TILE_EDGE_* flags), the blocks
     * (look * 2 + 1 when open above: a roof of icing), sugar glass, the waffle ledge, the licorice rope and the foundry's iron. */
    SPRITE_VILLAGE_GROUND_0 = SPRITE_BERNIE_HEAD_BLINK + 1,
    SPRITE_VILLAGE_DEEP_0 = SPRITE_VILLAGE_GROUND_0 + VILLAGE_GROUND_LOOKS * 4,
    SPRITE_VILLAGE_BLOCK_0 = SPRITE_VILLAGE_DEEP_0 + VILLAGE_GROUND_LOOKS * 4,
    SPRITE_VILLAGE_GLASS_0 = SPRITE_VILLAGE_BLOCK_0 + VILLAGE_BLOCK_LOOKS * 2,
    SPRITE_VILLAGE_WAFFLE_0 = SPRITE_VILLAGE_GLASS_0 + VILLAGE_GLASS_LOOKS,
    SPRITE_VILLAGE_ROPE_0 = SPRITE_VILLAGE_WAFFLE_0 + VILLAGE_WAFFLE_PIECES,
    SPRITE_VILLAGE_IRON_0 = SPRITE_VILLAGE_ROPE_0 + VILLAGE_ROPE_PIECES,

    /* The Elf Workshop's tiles (sprite_workshop_tiles.c): the plank floor under its iron binding (look * 4 + TILE_EDGE_* flags) and the planks under that, toy
     * crates (look * 2 + 1 when open above), gift boxes, the iron grating, and the brass pipe ladder. */
    SPRITE_WORKSHOP_FLOOR_0 = SPRITE_VILLAGE_IRON_0 + VILLAGE_IRON_LOOKS * 2,
    SPRITE_WORKSHOP_DEEP_0 = SPRITE_WORKSHOP_FLOOR_0 + WORKSHOP_FLOOR_LOOKS * 4,
    SPRITE_WORKSHOP_BLOCK_0 = SPRITE_WORKSHOP_DEEP_0 + WORKSHOP_FLOOR_LOOKS * 4,
    SPRITE_WORKSHOP_GIFT_0 = SPRITE_WORKSHOP_BLOCK_0 + WORKSHOP_BLOCK_LOOKS * 2,
    SPRITE_WORKSHOP_GRATE_0 = SPRITE_WORKSHOP_GIFT_0 + WORKSHOP_GIFT_LOOKS,
    SPRITE_WORKSHOP_PIPE_0 = SPRITE_WORKSHOP_GRATE_0 + WORKSHOP_GRATE_PIECES,

    /* Blizzard Pass's tiles (sprite_pass_tiles.c): the ice wall he climbs and the dead-tree branch he stands on (the rest are the forest's and the lake's, in moonlight). */
    SPRITE_PASS_ICEWALL_0 = SPRITE_WORKSHOP_PIPE_0 + WORKSHOP_PIPE_PIECES,
    SPRITE_PASS_BRANCH_0 = SPRITE_PASS_ICEWALL_0 + PASS_ICEWALL_PIECES,

    /* Glacier Slide's things in the way (sprite_slide.c): stones, rocks (by size class), ice blocks and snowmen (scarf * SLIDE_HATS + hat). Not polished: they carry their own outline. */
    SPRITE_SLIDE_STONE_0 = SPRITE_PASS_BRANCH_0 + PASS_BRANCH_PIECES,
    SPRITE_SLIDE_ROCK_0 = SPRITE_SLIDE_STONE_0 + SLIDE_STONE_LOOKS,
    SPRITE_SLIDE_ICE_0 = SPRITE_SLIDE_ROCK_0 + SLIDE_ROCK_LOOKS * SLIDE_ROCK_SIZES,
    SPRITE_SLIDE_SNOWMAN_0 = SPRITE_SLIDE_ICE_0 + SLIDE_ICE_LOOKS,

    /* The Icebound Wreck's tiles (sprite_wreck_tiles.c): the deck planks under their glaze and the hull planks under them (look * 4 + TILE_EDGE_* flags), cargo
     * crates (look * 2 + 1 when open above), treasure chests, a yardarm, a floating barrel and the frozen rope net. */
    SPRITE_WRECK_DECK_0 = SPRITE_SLIDE_SNOWMAN_0 + SLIDE_SNOWMAN_LOOKS * SLIDE_HATS,
    SPRITE_WRECK_HULL_0 = SPRITE_WRECK_DECK_0 + WRECK_DECK_LOOKS * 4,
    SPRITE_WRECK_CRATE_0 = SPRITE_WRECK_HULL_0 + WRECK_HULL_LOOKS * 4,
    SPRITE_WRECK_CHEST_0 = SPRITE_WRECK_CRATE_0 + WRECK_CRATE_LOOKS * 2,
    SPRITE_WRECK_YARD_0 = SPRITE_WRECK_CHEST_0 + WRECK_CHEST_LOOKS,
    SPRITE_WRECK_BARREL_0 = SPRITE_WRECK_YARD_0 + WRECK_SPAR_PIECES,
    SPRITE_WRECK_NET_0 = SPRITE_WRECK_BARREL_0 + WRECK_SPAR_PIECES,

    /* Abandoned Mine's tiles (sprite_mine_tiles.c): the scaffold board, the crumbling timber and the ore chest (the rock, the blocks and the ladders are the cave's and the forest's, in the dark). */
    SPRITE_MINE_PLANK_0 = SPRITE_WRECK_NET_0 + WRECK_NET_PIECES,
    SPRITE_MINE_TIMBER_0 = SPRITE_MINE_PLANK_0 + MINE_PLANK_PIECES,
    SPRITE_MINE_CHEST_0 = SPRITE_MINE_TIMBER_0 + MINE_TIMBER_LOOKS,

    /* The Snow Fort's tiles (sprite_fort_tiles.c). */
    SPRITE_FORT_TOP_0 = SPRITE_MINE_CHEST_0 + MINE_CHEST_LOOKS,
    SPRITE_FORT_WALL_0 = SPRITE_FORT_TOP_0 + FORT_TOP_LOOKS * 4,
    SPRITE_FORT_GLAZE_0 = SPRITE_FORT_WALL_0 + FORT_TOP_LOOKS * 4,
    SPRITE_FORT_BLOCK_0 = SPRITE_FORT_GLAZE_0 + FORT_TOP_LOOKS * 4,
    SPRITE_FORT_CRACKED_0 = SPRITE_FORT_BLOCK_0 + FORT_BLOCK_LOOKS * 2,
    SPRITE_FORT_GATE = SPRITE_FORT_CRACKED_0 + FORT_CRACKED_LOOKS,
    SPRITE_FORT_PLANK_0 = SPRITE_FORT_GATE + 1,
    SPRITE_FORT_LEDGE_0 = SPRITE_FORT_PLANK_0 + FORT_PLANK_PIECES,

    /* Reindeer Stables' tiles (sprite_stables_tiles.c): the barn's timber floor under its straw and the timber under it (look * 4 + TILE_EDGE_* flags), hay-bale blocks (look * 2 + 1 when open above) and the loft boards. */
    SPRITE_STABLES_FLOOR_0 = SPRITE_FORT_LEDGE_0 + 4,
    SPRITE_STABLES_DEEP_0 = SPRITE_STABLES_FLOOR_0 + STABLES_FLOOR_LOOKS * 4,
    SPRITE_STABLES_BALE_0 = SPRITE_STABLES_DEEP_0 + STABLES_FLOOR_LOOKS * 4,
    SPRITE_STABLES_BOARD_0 = SPRITE_STABLES_BALE_0 + STABLES_BALE_LOOKS * 2,

    SPRITE_STABLES_LAMP = SPRITE_STABLES_BOARD_0 + STABLES_BOARD_PIECES,

    /* Arctic Falls' ice ledge (sprite_falls_ledge.c): the one-way plank of frozen water. */
    SPRITE_FALLS_LEDGE_0 = SPRITE_STABLES_LAMP + 1,

    /* The Clocktower's tiles (sprite_clock_tiles.c). */
    SPRITE_CLOCK_FLOOR_0 = SPRITE_FALLS_LEDGE_0 + FALLS_LEDGE_PIECES,
    SPRITE_CLOCK_DEEP_0 = SPRITE_CLOCK_FLOOR_0 + CLOCK_FLOOR_LOOKS * 4,
    SPRITE_CLOCK_BLOCK_0 = SPRITE_CLOCK_DEEP_0 + CLOCK_DEEP_LOOKS * 4,
    SPRITE_CLOCK_GEARBOX = SPRITE_CLOCK_BLOCK_0 + CLOCK_BLOCK_LOOKS * 2,
    SPRITE_CLOCK_SHELF_0 = SPRITE_CLOCK_GEARBOX + 1,
    SPRITE_CLOCK_LADDER_0 = SPRITE_CLOCK_SHELF_0 + CLOCK_SHELF_PIECES,
    SPRITE_CLOCK_WALL_0 = SPRITE_CLOCK_LADDER_0 + CLOCK_LADDER_PIECES,

    /* The Hot Springs' tiles (sprite_hotsprings_tiles.c). */
    SPRITE_HOT_SNOW_0 = SPRITE_CLOCK_WALL_0 + CLOCK_WALL_LOOKS,
    SPRITE_HOT_MOSS_0 = SPRITE_HOT_SNOW_0 + HOT_TILE_LOOKS * 4,
    SPRITE_HOT_ROCK_0 = SPRITE_HOT_MOSS_0 + HOT_TILE_LOOKS * 4,
    SPRITE_HOT_WET_0 = SPRITE_HOT_ROCK_0 + HOT_TILE_LOOKS * 4,
    SPRITE_HOT_BLOCK_0 = SPRITE_HOT_WET_0 + HOT_TILE_LOOKS * 4,
    SPRITE_HOT_DECK_0 = SPRITE_HOT_BLOCK_0 + HOT_BLOCK_LOOKS * 2,
    SPRITE_HOT_BAMBOO_0 = SPRITE_HOT_DECK_0 + HOT_PIECES,
    SPRITE_HOT_PLANK_0 = SPRITE_HOT_BAMBOO_0 + HOT_PIECES,
    SPRITE_HOT_LADDER_0 = SPRITE_HOT_PLANK_0 + 4,

    /* The Snow Queen's Halls (sprite_halls_tiles.c): the mirror floor, deep marble, stair treads, marble walls, balconies, crumbling ledges. */
    SPRITE_HALLS_FLOOR_0 = SPRITE_HOT_LADDER_0 + 2,
    SPRITE_HALLS_DEEP_0 = SPRITE_HALLS_FLOOR_0 + HALLS_FLOOR_LOOKS * 4,
    SPRITE_HALLS_STEP_0 = SPRITE_HALLS_DEEP_0 + HALLS_BLOCK_LOOKS * 4,
    SPRITE_HALLS_WALL_0 = SPRITE_HALLS_STEP_0 + HALLS_BLOCK_LOOKS * 4,
    SPRITE_HALLS_LEDGE_0 = SPRITE_HALLS_WALL_0 + HALLS_BLOCK_LOOKS * 4,
    SPRITE_HALLS_CRUMBLE_0 = SPRITE_HALLS_LEDGE_0 + HALLS_LEDGE_PIECES,

    SPRITE_HALLS_CASKET_0 = SPRITE_HALLS_CRUMBLE_0 + HALLS_LEDGE_PIECES,
    /* The finale's ground: the catacombs' stones (sprite_catacomb_tiles.c) and the Cold Cemetery's frozen earth (sprite_cemetery_tiles.c), look * 4 + TILE_EDGE_* flags. */
    SPRITE_CATACOMB_FLOOR_0 = SPRITE_HALLS_CASKET_0 + HALLS_CASKET_LOOKS,
    SPRITE_CATACOMB_DEEP_0 = SPRITE_CATACOMB_FLOOR_0 + CATACOMB_TILE_LOOKS * 4,
    SPRITE_CEMETERY_GROUND_0 = SPRITE_CATACOMB_DEEP_0 + CATACOMB_TILE_LOOKS * 4,
    SPRITE_CEMETERY_DEEP_0 = SPRITE_CEMETERY_GROUND_0 + CEMETERY_TILE_LOOKS * 4,

    SPRITE_CLAIRE_0 = SPRITE_CEMETERY_DEEP_0 + CEMETERY_TILE_LOOKS * 4,   /* his sister's frames, in the order of sprite_claire.c */

    /* The two of them sitting on Glacier Slide's sledge (sprite_seated.c): their own bitmaps, seated, one sprite for each rider, look and tilt of the slope. */
    SPRITE_SEATED_0 = SPRITE_CLAIRE_0 + CLAIRE_FRAMES,

    SPRITE_HAT_0 = SPRITE_SEATED_0 + SEATED_RIDERS * SEATED_LOOKS * SEATED_TILTS,     /* the hats, each from the side and from behind (sprite_hat.c) */

    SPRITE_BARNEY_0 = SPRITE_HAT_0 + (HAT_COUNT - 1) * HAT_VIEWS,       /* his dog's frames, in the order of BarneyFrame (sprite_barney.c) */

    SPRITE_COUNT = SPRITE_BARNEY_0 + BARNEY_FRAMES
} SpriteId;

/*
 * Where each cane sprite is gripped or planted, in its own pixels (x from the
 * left, y from the top), for a sprite facing right. For a flipped one the
 * renderer mirrors the x.
 */
enum {
    BOOMERANG_STAND_BASE_X = BOOMERANG_STAND_W / 2, /* where it meets the snow, */
    BOOMERANG_STAND_BASE_Y = 23,                    /* in its own pixels */
    CANE_STAND_BASE_X = 14,     /* the shaft's middle... */
    CANE_STAND_BASE_Y = 25,     /* ...where it meets the snow */
    CANE_CARRY_GRIP_X = 3,
    CANE_CARRY_GRIP_Y = 20,
    CANE_BACK_GRIP_X = 19,
    CANE_BACK_GRIP_Y = 20,
    CANE_SWING_GRIP_X = 1,
    CANE_SWING_GRIP_Y = 8
};

/*
 * The planted-cane sprite that leans `tilt` degrees (clamped to what exists,
 * rounded to the nearest step), for a sprite drawn flipped when `flipped`: a
 * mirrored sprite leans the other way, so this picks the opposite one.
 */
SpriteId sprite_cane_stand(float tilt, bool flipped);

/*
 * A tree sprite is its tree's height and width plus a margin: TREE_PAD_X on
 * each side (drooping boughs, snow, the outline), TREE_PAD_TOP above, and
 * TREE_PAD_BELOW rows under the snow line (the foot of the trunk, sunk into
 * the ground; for a tree in front the renderer draws the ground over them). The tip stands on the sprite's middle column; to place one,
 * the sprite's width / 2 is the column of the trunk and the snow line is
 * TREE_PAD_BELOW rows above its bottom.
 */
enum { TREE_PAD_X = 3, TREE_PAD_TOP = 1, TREE_PAD_BELOW = 2 };

/* The sprite for a tree of size step `size` and snow pattern `look`. */
SpriteId sprite_tree(int size, int look);

/*
 * The parts of a snowman. Each is drawn with its axis (the line between its two
 * middle columns, the snowman's own x = 0) at half its width:
 *  - the bottom ball: its base is the snowman's base, SNOWMAN_PAD_BELOW rows
 *    above the sprite's bottom;
 *  - the head: its middle is the sprite's middle, in both directions;
 *  - the hat: its underside is the sprite's bottom;
 *  - a ball: its middle is the sprite's middle.
 * A face's eyes are not painted (the evil ones glow): they go at the columns
 * and rows below, in the head sprite, relative to its axis.
 */
enum {
    SNOWMAN_BODY_PAD_X = 3,
    SNOWMAN_PAD_BELOW = 1,
    SNOWMAN_HEAD_PAD = 2,
    SNOWMAN_HAT_PAD_X = 1,
    SNOWMAN_EYE_ROW = 4,        /* the top row of the eyes, down from the head's top */
    SNOWMAN_EYE_FAR_X = -4,     /* the far eye's left column, from the axis */
    SNOWMAN_EYE_NEAR_X = 2      /* the near eye's */
};

SpriteId sprite_snowman_body(int squash_level);
SpriteId sprite_snowman_head(int face);                 /* a SnowmanFace */
SpriteId sprite_snowman_ball(int size);
int snowman_ball_diameter(int size);                    /* px, for a ball size */

/* The biplane's sprite for a tilt `step` (plane.h, -PLANE_PITCH_STEPS..+PLANE_PITCH_STEPS: clamped), the level one at 0. */
SpriteId sprite_biplane(int step);

/* Where the top of Bernie's head is in a frame: the cell's column and row of the
 * head's top-left corner (the head is 14 wide). False for a frame with no head
 * to speak of (the tucked-up somersault). */
bool sprite_head_crown(SpriteId id, int *x, int *y);

/* Where the arm he throws up in front of his face is in a frame, 5 wide and 10 tall (the uppercut): false for a frame without one. */
bool sprite_raised_arm(SpriteId id, int *x, int *y);

typedef enum PenguinFrame {
    PENGUIN_STAND,
    PENGUIN_STEP_A,         /* a waddle: leaning one way, a foot up */
    PENGUIN_STEP_B,         /* ...and the other way */
    PENGUIN_HURT            /* eyes wide, flippers up: thrown, or dazed */
} PenguinFrame;

/* The penguin sprite for size step `size` (see penguin.h) in `frame`. */
SpriteId sprite_penguin(int size, PenguinFrame frame);
SpriteId sprite_penguin_frozen(int size, PenguinFrame frame);     /* the same, frozen by the Icy Sword */

/*
 * The sword sprite closest to `degrees` (0 forward, -90 up, +90 down, for a
 * Bernie facing right; the renderer mirrors it for the other way). The hand is
 * the middle of the sprite, SLASH_SIZE / 2 from its left and top.
 */
SpriteId sprite_cane_slash(float degrees);

/* The Icy Sword's sprite for the same lean / angle as the cane's (sprite_icy_sword.c). */
SpriteId sprite_icy_stand(float tilt, bool flipped);
SpriteId sprite_icy_slash(float degrees);

/*
 * The golden boomerang turned `degrees` clockwise from resting open to the
 * right (any number; the nearest of BOOMERANG_SPIN_FRAMES), its middle in the
 * middle of the sprite; and the one stuck in the snow, leaning `tilt` degrees
 * (clamped), picked for a sprite drawn flipped when `flipped`.
 */
SpriteId sprite_boomerang_spin(float degrees);
SpriteId sprite_boomerang_stand(float tilt, bool flipped);

/* The coin sprite `turn` of a full turn round (0..1, wrapping; 0 shows its face). */
SpriteId sprite_coin(float turn);

/* Glacier Slide's obstacles: the stone of a look, the rock of a look whose height in px is nearest `height`, an ice block's look, and a snowman of a look (its scarf and hat). Each looks are wrapped. */
SpriteId sprite_slide_stone(int look);
SpriteId sprite_slide_rock(int look, float height);
SpriteId sprite_slide_ice(int look);
SpriteId sprite_slide_snowman(int look, int hat);
float sprite_slide_rock_height(int size);

typedef struct SpriteSheet {
    SDL_Texture *atlas;
    SDL_Surface *atlas_art;     /* what the atlas was made from, kept to repaint Bernie on (sprites_dress) */
    SDL_Texture *wardrobe;      /* Bernie standing in each garment, for the wardrobe: see sprites_wardrobe_cell() */
    SDL_Texture *items;         /* the items of the options menu, in colour and in greys: see item_icons.h */
    Outfit outfit;              /* what he wears in the pictures */
    Backdrop backdrop;          /* sky, stars, aurora, parallax scenery */
    CaveBackdrop cave_backdrop; /* the cave's wall and rock formations */
    HotspringsBackdrop hotsprings_backdrop;   /* the Hot Springs: a rosy sunset over jade terraces and bathhouses */
    FallsBackdrop falls_backdrop; /* Arctic Falls: a polar sky, the tiered waterfall, ice walls and huts */
    LakeBackdrop lake_backdrop; /* the lake's sunny day: sky, clouds, mountains, pines, yetis */
    ClockBackdrop clock_backdrop;       /* the Clocktower: the backs of the great faces, gear trains in silhouette, pipes and lamps */
    WorkshopBackdrop workshop_backdrop; /* the Elf Workshop: the hall at night, machines, cogs, pipes, warming toward the boiler hall */
    StablesBackdrop stables_backdrop; /* Reindeer Stables: a midnight valley, the barns with their lit windows, a silo and a windmill, the near posts, beams and lanterns */
    WreckBackdrop wreck_backdrop; /* the Icebound Wreck: a frozen bay at pale dawn, a low sun, wrecks standing off, leaning masts and torn sails, hull ribs and frozen chains */
    FortBackdrop fort_backdrop; /* the Snow Fort: a twilight of violet and rose, a rising moon, far towers and banners, the near walls with their glowing arrow slits */
    MineBackdrop mine_backdrop; /* Abandoned Mine: the black of a cavern, a ceiling lost in the dark, timber frames and rails, dark rock pillars hung with stalactites */
    PassBackdrop pass_backdrop; /* Blizzard Pass: a moonlit mountain pass, a huge moon, aurora, peaks, snow walls and a ruined watchtower, icy cliffs */
    VillageBackdrop village_backdrop;   /* Gingerbread Village's golden hour: houses, gumdrop trees, the foundry at the end */
    SlideBackdrop slide_backdrop;   /* Glacier Slide's: a sunrise over the Alps, pink clouds, peaks, pine ridges */
    SkyBackdrop sky_backdrop;   /* Aurora Ridge's: sunny blue, clouds, a sea of cloud and peaks below, a mild aurora */
    HallsBackdrop halls_backdrop;   /* the Snow Queen's Halls: a crystal vault, a mirrored arcade, carved pillars and drapes */
    SDL_Texture *halls_capture;     /* a clear sheet the halls' room is painted onto for its mirrors to show (NULL: no mirrors' pictures) */
    Lighting lighting;          /* glows and the vignette */
    RoomArt rooms[HOUSE_ROOM_COUNT];   /* every room of the house, painted whole (see room_art.h) */
    int view_w;                 /* logical screen width the sky was painted for */
    SDL_Rect rects[SPRITE_COUNT];
} SpriteSheet;

/*
 * Builds all textures. The sky is painted `view_w` pixels wide (the logical
 * screen width, at least MIN_SCREEN_W) so it fits without stretching.
 * On failure nothing is left allocated.
 */
bool sprites_create(SpriteSheet *sheet, SDL_Renderer *renderer, int view_w);

/*
 * Dresses Bernie: repaints every picture of him in `outfit`, and those of the wardrobe (he, in what
 * he wears, but for the one garment shown). False when it could not be done: the pictures are then
 * as they were. sprites_create() leaves him in what he has always worn.
 */
bool sprites_dress(SpriteSheet *sheet, SDL_Renderer *renderer, const Outfit *outfit);

/* Where in `sheet->wardrobe` he wears garment `index` of `piece`, SPRITE_PLAYER_SIZE square. */
SDL_Rect sprites_wardrobe_cell(int piece, int index);

void sprites_destroy(SpriteSheet *sheet);

#endif /* BERNIE_SPRITES_H */
