/*
 * sprites.h - Pixel art, authored as ASCII bitmaps or painted by small
 * routines in sprites.c and packed into a single texture atlas at start-up
 * (no asset files to ship).
 */
#ifndef BERNIE_SPRITES_H
#define BERNIE_SPRITES_H

#include <SDL.h>
#include <stdbool.h>

#include "backdrop.h"
#include "lighting.h"
#include "tilestyle.h"

enum {
    FLAG_FRAMES = 3,
    SHADOW_SIZES = 3,
    PUFF_SIZES = 4,             /* 3, 5, 7 and 9 pixels across */

    TILE_EDGE_LEFT = 1,         /* flags: the neighbour on that side is open */
    TILE_EDGE_RIGHT = 2,
    BRICK_SNOWY = 2,            /* flags added to a brick variant */
    BRICK_ICICLES = 4
};

typedef enum SpriteId {
    /* Bernie: every frame is a SPRITE_PLAYER_SIZE square, drawn facing right,
     * with his hitbox centred horizontally and its bottom on the last row. */
    SPRITE_PLAYER_IDLE,
    SPRITE_PLAYER_WALK_0,
    SPRITE_PLAYER_WALK_1,
    SPRITE_PLAYER_WALK_2,
    SPRITE_PLAYER_JUMP,
    SPRITE_PLAYER_UPPERCUT,     /* arm thrown up at a present overhead */
    SPRITE_PLAYER_DUCK,
    SPRITE_PLAYER_DUCK_WALK_0,  /* the shuffle: one boot, then the other, lifts */
    SPRITE_PLAYER_DUCK_WALK_1,
    SPRITE_PLAYER_PUNCH,
    SPRITE_PLAYER_PUNCH_WALK_0, /* punching while striding */
    SPRITE_PLAYER_PUNCH_WALK_1,
    SPRITE_PLAYER_PUNCH_AIR,
    SPRITE_PLAYER_PUNCH_DUCK,
    SPRITE_PLAYER_PUNCH_DUCK_WALK_0,
    SPRITE_PLAYER_PUNCH_DUCK_WALK_1,
    SPRITE_PLAYER_SNOW_BEND,    /* the snow cycle: lean down to the snow, */
    SPRITE_PLAYER_SNOW_SCOOP,   /* pack a ball in the hand, */
    SPRITE_PLAYER_SNOW_WIND,    /* stand with the arm cocked back, */
    SPRITE_PLAYER_SNOW_SWING,   /* arm forward, the ball still in the fist */
    SPRITE_PLAYER_SNOW_THROW,   /* the ball is gone: follow-through */

    /*
     * Terrain. Tiles come in variants (picked per cell by the renderer, so the
     * ground is not a wallpaper) and with their open sides rounded off or
     * shaded. Index a range with tile_variant * 4 + TILE_EDGE_* flags.
     */
    SPRITE_TILE_SNOW_0,         /* snow-capped; used unless ground lies above */
    SPRITE_TILE_EARTH_0 = SPRITE_TILE_SNOW_0 + GROUND_VARIANTS * 4,
    SPRITE_TILE_BRICK_0 = SPRITE_TILE_EARTH_0 + GROUND_VARIANTS * 4,
    SPRITE_TILE_PRESENT_0 = SPRITE_TILE_BRICK_0 + BRICK_VARIANTS * 4,

    SPRITE_GOAL_TOP = SPRITE_TILE_PRESENT_0 + PRESENT_VARIANTS,
                                /* a star above the pole; the flag is below */
    SPRITE_GOAL_POLE,           /* a plain stretch of the pole */
    SPRITE_GOAL_FLAG_0,         /* three frames of the flag waving */

    SPRITE_SNOWBALL = SPRITE_GOAL_FLAG_0 + FLAG_FRAMES,
    SPRITE_BURST_0,
    SPRITE_BURST_1,

    SPRITE_SHADOW_0,            /* a blob shadow: large, medium, small */
    SPRITE_PUFF_0 = SPRITE_SHADOW_0 + SHADOW_SIZES,    /* dust balls, small to large */

    SPRITE_COUNT = SPRITE_PUFF_0 + PUFF_SIZES
} SpriteId;

enum {
    SPRITE_PLAYER_SIZE = 24
};

typedef struct SpriteSheet {
    SDL_Texture *atlas;
    Backdrop backdrop;          /* sky, stars, aurora, parallax scenery */
    Lighting lighting;          /* glows and the vignette */
    int view_w;                 /* logical screen width the sky was painted for */
    SDL_Rect rects[SPRITE_COUNT];
} SpriteSheet;

/*
 * Builds all textures. The sky is painted `view_w` pixels wide (the logical
 * screen width, at least MIN_SCREEN_W) so it fits without stretching.
 * On failure nothing is left allocated.
 */
bool sprites_create(SpriteSheet *sheet, SDL_Renderer *renderer, int view_w);
void sprites_destroy(SpriteSheet *sheet);

#endif /* BERNIE_SPRITES_H */
