/*
 * game.h - Complete simulation state of one running game.
 *
 * Contains no rendering or platform code: feed it Input once per tick.
 */
#ifndef BERNIE_GAME_H
#define BERNIE_GAME_H

#include <stdbool.h>

#include "debris.h"
#include "geometry.h"
#include "input.h"
#include "player.h"
#include "projectile.h"
#include "tilemap.h"

typedef struct Game {
    TileMap map;
    Vec2 spawn;                 /* where Bernie's feet start and respawn */
    Player player;
    ProjectilePool projectiles;
    DebrisPool debris;
} Game;

/*
 * Loads the test room, `cols` tiles wide (see levels.h), and places Bernie.
 * Returns false on failure.
 */
bool game_init(Game *game, int cols);
void game_free(Game *game);

/* Advances the simulation by one fixed tick. */
void game_update(Game *game, const Input *input);

#endif /* BERNIE_GAME_H */
