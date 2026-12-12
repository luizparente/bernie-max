/*
 * game_springs.[ch] - The gumdrop springs and the world: landing on a cap from above flings Bernie up (the green one a little more than a jump's height again, the red one
 * to the high roofs), in any state he falls in (a somersault ends, he may somersault again). Walking into one from the side does nothing.
 */
#ifndef BERNIE_GAME_SPRINGS_H
#define BERNIE_GAME_SPRINGS_H

#include "world/game.h"

/* `fall_before`: his vertical speed before the player's own update this tick (a landing zeroes it). */
void game_update_springs(Game *game, float fall_before);

#endif /* BERNIE_GAME_SPRINGS_H */
