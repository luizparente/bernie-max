/*
 * game_breaks.[ch] - What a weapon in his hand does to the things a fist is for (the user, 2026-12-21: "make sure that all items (weapons) that bernie finds still allow him to break NPCs free
 * when he finds them. and also break breakable walls and blocks").
 *
 * Whatever he holds, its swing or cast reaches as far as his fist does, so a new weapon gets this by being held: nothing here names one. What flies or rings out of a weapon reaches too.
 * Blocks break, the two breakable walls give way (the falls' frost wall and the fort's cracked bricks, which no bare fist breaks), and captives are freed, the village's included.
 * The gates that a lever works (TILE_GATE) are not walls and stay; the Clocktower's brass panel, which any blow sends up, goes up, and the Hot Springs' steam curtain parts (game_hot_scenery.c).
 */
#ifndef BERNIE_GAME_BREAKS_H
#define BERNIE_GAME_BREAKS_H

#include "world/game.h"

/* What gave way in the last tick (game->break_events), for the sounds. */
enum { BREAK_EVENT_FROST = 1, BREAK_EVENT_CRACKED = 2 };

/* One tick, after every weapon has moved. (`break_events` is cleared at the start of the game's tick.) */
void game_update_breaks(Game *game);

/* Everything inside a ring a weapon opens (the Chrono Pocket Watch's) breaks, gives way and goes free. */
void game_breaks_ring(Game *game, Vec2 centre, float radius);

#endif /* BERNIE_GAME_BREAKS_H */
