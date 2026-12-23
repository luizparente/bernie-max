/*
 * player_punch.[ch] - Punching and swinging the sword: the fist, what a blow
 *   breaks and what a head bumps.
 */
#ifndef BERNIE_PLAYER_PUNCH_H
#define BERNIE_PLAYER_PUNCH_H

#include "player/player.h"

/* Destroys breakable tiles under `area`, sprays their fragments and returns
 * how many broke. */
int player_break_tiles(TileMap *map, Rect area, DebrisPool *debris);

/*
 * Cracks open whatever breakable block Bernie just hit with his head. Only a
 * real break counts as an uppercut; bumping a brick is just a bump.
 */
void player_bump_head(Player *player, TileMap *map, DebrisPool *debris);

void player_try_punch(Player *player, const Input *input, TileMap *map,
                      PenguinField *penguins, DebrisPool *debris);

/* The same box while any swing is live, a weapon's cast included: what a held weapon frees and breaks (world/game_breaks.h). */
bool player_swing_rect(const Player *player, Rect *out);

#endif /* BERNIE_PLAYER_PUNCH_H */
