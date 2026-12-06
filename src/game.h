/*
 * game.h - Complete simulation state of one running game.
 *
 * Contains no rendering or platform code: feed it Input once per tick.
 *
 * A game plays generated levels (see levelgen.h). Falling into a pit costs a
 * death and restarts the same level; reaching the goal pole builds the next,
 * different, level from a seed derived from this one.
 */
#ifndef BERNIE_GAME_H
#define BERNIE_GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "boomerang.h"
#include "camera.h"
#include "candycane.h"
#include "debris.h"
#include "enemy.h"
#include "geometry.h"
#include "input.h"
#include "levelgen.h"
#include "player.h"
#include "projectile.h"
#include "tilemap.h"

typedef struct Game {
    TileMap map;
    CaneField canes;            /* candy canes still standing in the snow */
    BoomerangPickup boomerang_item; /* the golden boomerang, until he takes it */
    EnemyField enemies;         /* the evil penguins, walking or thrown */
    TreeField trees;            /* scenery: pines Bernie walks past, never into */
    SnowmanField snowmen;       /* scenery: one on top of every terrace platform */
    Vec2 spawn;                 /* where Bernie's feet start and respawn */
    bool has_goal;              /* false in the test room */
    int goal_col;
    int goal_row;
    Player player;
    ProjectilePool projectiles;
    ProjectilePool foe_balls;   /* snowballs the snowmen have thrown at him */
    DebrisPool debris;
    Camera camera;
    int view_w;                 /* logical screen width, in pixels */

    bool generated;             /* generated levels, not the test room */
    LevelParams params;
    uint32_t seed;              /* of the level being played */
    int level_ticks;            /* time spent on this level, in ticks */
    int deaths;                 /* falls into pits, over the whole game */
    int levels_completed;
} Game;

/*
 * Starts a game on the level built from `seed` and `params` (sanitised as
 * level_generate() does), for a screen `view_w` pixels wide. Returns false on
 * failure; the game then owns nothing.
 */
bool game_init(Game *game, int view_w, uint32_t seed,
               const LevelParams *params);

/*
 * Starts on the hand-made single-screen test room instead (see levels.h),
 * built to fit `view_w`. It has no goal and no pits.
 */
bool game_init_test_room(Game *game, int view_w);

void game_free(Game *game);

/* Advances the simulation by one fixed tick. */
void game_update(Game *game, const Input *input);

/* World x of the goal pole's centre; only meaningful when has_goal. */
float game_goal_x(const Game *game);

#endif /* BERNIE_GAME_H */
