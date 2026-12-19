/*
 * draw_deckhands.[ch] - The Icebound Wreck's five trapped deckhands (the villager field again): a sailor in a striped shirt and a bandana (four colourings), with a worried face, tied with rope and hanging in
 *   a cargo net from a ring. A blow cracks the net (it shakes, its strands snap) and he drops free, leaving the cords on the deck, and hops for joy with his arms up.
 *   Hand-pixelled (deckhand_art.h).
 */
#ifndef BERNIE_DRAW_DECKHANDS_H
#define BERNIE_DRAW_DECKHANDS_H

#include <SDL.h>

#include "npc/villager.h"
#include "render/sprites.h"
#include "world/game.h"

#define DECKHAND_REACH_X  13   /* the net is 24 wide */
#define DECKHAND_REACH_UP 38   /* ...and 36 tall; a hop is HOP px more (a free sailor with his arms up is 28 + the hop) */

/* One deckhand with his feet at screen pixel (sx, sy); border-tested within DECKHAND_REACH_X / DECKHAND_REACH_UP. */
void draw_deckhand_at(SDL_Renderer *renderer, const Villager *hand, int sx, int sy, float time);

void draw_deckhands(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_DECKHANDS_H */
