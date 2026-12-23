/*
 * game_watch.[ch] - The Chrono Pocket Watch and the world: a pulse opens a ring in which time stands still. Works wherever he carries it (in the tower it stops the works and its creatures; anywhere, a snowman's snowball).
 */
#ifndef BERNIE_GAME_WATCH_H
#define BERNIE_GAME_WATCH_H

#include "world/game.h"

/* One tick: the pulse he has just let go of, the ring's time, and the snowballs inside it (call after the projectiles have moved). */
void game_update_watch(Game *game);

/* The ring's radius while time stands still in it (0: no ring). */
float game_watch_stop_radius(const Game *game);

#endif /* BERNIE_GAME_WATCH_H */
