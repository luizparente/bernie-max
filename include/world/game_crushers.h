/*
 * game_crushers.[ch] - The Candy Cane Crushers and the world: they hop, their landings send shockwaves along the street, every blow is one hit on them (two break
 * one), and touching one or its shockwave shoves him like a penguin does.
 */
#ifndef BERNIE_GAME_CRUSHERS_H
#define BERNIE_GAME_CRUSHERS_H

#include "world/game.h"

/* One tick of the crushers, and what he strikes them with (fist, somersault, boomerang, fireball). */
void game_update_crushers(Game *game);

/* A crusher he walks into, or a shockwave that runs under him, shoves him like a penguin does. */
void game_shove_player_from_crushers(Game *game);

#endif /* BERNIE_GAME_CRUSHERS_H */
