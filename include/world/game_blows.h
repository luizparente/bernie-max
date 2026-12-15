/*
 * game_blows.[ch] - Every blow that Bernie (and Claire) can strike with, handed to one creature field: the fist, his sister's fist, a somersault, the boomerang, the fireball and
 * what is in the lantern's slot (the Yo-Yo, the bell's ring). A creature's rule that does nothing special (a flung one, no stomp) calls this once instead of writing the list again.
 */
#ifndef BERNIE_GAME_BLOWS_H
#define BERNIE_GAME_BLOWS_H

#include "world/game.h"

/* `strike(field, box, dir)` strikes what is in `box`, tossed toward `dir`, and gives how many it struck. */
typedef int (*BlowStrike)(void *field, Rect box, int dir);

/* Lets every blow of the moment strike through `strike`; says so to the fireball and the item when one landed. */
void game_apply_blows(Game *game, BlowStrike strike, void *field);

#endif /* BERNIE_GAME_BLOWS_H */
