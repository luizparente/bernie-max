/*
 * game_birds.[ch] - The evil birds and the plane (Aurora Ridge): they fly by, go for it when it comes close, and one that touches it knocks it out of the sky.
 *
 * `game_update_birds` is the birds' tick: they come in at the screen's right edge, look at the plane (where it is, and whether it can be hurt now:
 * not while it is thrown, away or blinking) and fly. `game_knock_plane_with_birds` is the rule between the two: the nearest bird touching the plane's hit
 * box (plane_rect) throws it (plane_knock) and is ruffled. Neither does anything once the stage is won: the plane is on its way out of the sky.
 */
#ifndef BERNIE_GAME_BIRDS_H
#define BERNIE_GAME_BIRDS_H

#include "world/game.h"

/* One tick of the birds, looking at the plane. */
void game_update_birds(Game *game);

/* The plane meets a bird: knocked out of the sky. True when it was. */
bool game_knock_plane_with_birds(Game *game);

#endif /* BERNIE_GAME_BIRDS_H */
