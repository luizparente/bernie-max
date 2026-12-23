/*
 * game_graveyard.[ch] - The dead of the two last stages: the heaps of bones that get up, and in the Cold Cemetery the Grave Crawlers that come up as they walk (one chance in five for each
 * stretch of ground, the user's 20%), the ghosts and the crows.
 */
#ifndef BERNIE_GAME_GRAVEYARD_H
#define BERNIE_GAME_GRAVEYARD_H

#include "world/game.h"

void game_update_graveyard(Game *game);
void game_shove_player_from_graveyard(Game *game);

/* The Witch raises the dead: a Grave Crawler and a skeleton near him (no more than a few up at once). */
void game_graveyard_summon(Game *game);

/* She is beaten: the Crawlers sink back, the skeletons fall down and stay down. */
void game_graveyard_rest(Game *game);

#endif /* BERNIE_GAME_GRAVEYARD_H */
