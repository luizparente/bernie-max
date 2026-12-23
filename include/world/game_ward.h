/*
 * game_ward.[ch] - The powers that knock enemy shots out of the air: the Winter Staff's bubble and the Crane Fan's gust, the same against every stage's shots. A shot ended is remembered for
 * one tick (game->ward) so it goes in a burst and never just blinks out.
 */
#ifndef BERNIE_GAME_WARD_H
#define BERNIE_GAME_WARD_H

#include "world/game.h"

/* Ends every shot touching `area`; `globs` false leaves the toads' water to the fan, which blows it back. Returns how many. */
int game_ward_area(Game *game, Rect area, bool globs);

/* Ends every shot within `radius` px of `centre`. Returns how many. */
int game_ward_circle(Game *game, Vec2 centre, float radius);

#endif /* BERNIE_GAME_WARD_H */
