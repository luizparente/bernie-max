/*
 * sprites.h - Pixel art, authored as ASCII bitmaps in sprites.c and packed
 * into a single texture atlas at start-up (no asset files to ship).
 */
#ifndef BERNIE_SPRITES_H
#define BERNIE_SPRITES_H

#include <SDL.h>
#include <stdbool.h>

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

    SPRITE_TILE_GROUND_TOP,     /* snow-capped; used unless ground lies above */
    SPRITE_TILE_GROUND,
    SPRITE_TILE_BRICK,
    SPRITE_TILE_PRESENT,
    SPRITE_GOAL_TOP,            /* candy-cane pole with a star and a flag */
    SPRITE_GOAL_POLE,           /* a plain stretch of the pole */

    SPRITE_SNOWBALL,
    SPRITE_BURST_0,
    SPRITE_BURST_1,

    SPRITE_COUNT
} SpriteId;

enum {
    SPRITE_PLAYER_SIZE = 24
};

/*
 * A strip of scenery that repeats seamlessly. It scrolls at a fraction of the
 * camera's speed, so the further away a layer is, the slower it moves.
 */
typedef struct ParallaxLayer {
    SDL_Texture *texture;
    int width;                  /* of one repeat, in pixels */
    int speed_percent;          /* share of the camera's movement */
} ParallaxLayer;

enum {
    PARALLAX_LAYER_COUNT = 3
};

typedef struct SpriteSheet {
    SDL_Texture *atlas;
    SDL_Texture *sky;           /* fixed: night sky, stars, moon, the abyss */
    ParallaxLayer layers[PARALLAX_LAYER_COUNT];     /* far to near */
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
