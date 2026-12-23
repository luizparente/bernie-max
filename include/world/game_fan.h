/*
 * game_fan.[ch] - The Silver Crane Fan's gust, in any stage he carries it to: it bites what is in front of him for one tick, blows fog, steam, curtains, snowballs and scalding water about, and shoves floating logs.
 */
#ifndef BERNIE_GAME_FAN_H
#define BERNIE_GAME_FAN_H

#include "world/game.h"

/* Each tick, before the creatures: a gust asked for by his cast begins; the one in the air ages. */
void game_update_fan(Game *game);
/* The box the gust bites in this tick (false when it does not). */
bool game_fan_blow(const Game *game, Rect *box, int *dir);

#endif /* BERNIE_GAME_FAN_H */
