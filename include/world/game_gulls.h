/*
 * game_gulls.[ch] - The seagulls and the world: they fly, what he strikes them with knocks them out of the sky, and what they peck shoves him.
 */
#ifndef BERNIE_GAME_GULLS_H
#define BERNIE_GAME_GULLS_H

#include "world/game.h"

/* One tick of the gulls, and what he strikes them with (fist, somersault, boomerang, fireball). `middle` is where they look (his middle). */
void game_update_gulls(Game *game, Vec2 middle);

/* A gull stooping, jabbing or climbing into him shoves him like a penguin does. */
void game_shove_player_from_gulls(Game *game);

#endif /* BERNIE_GAME_GULLS_H */
