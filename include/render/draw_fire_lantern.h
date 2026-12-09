/*
 * draw_fire_lantern.[ch] - The Fire Lantern: floating over a stone on the floor of the cave, and on his fist.
 */
#ifndef BERNIE_DRAW_FIRE_LANTERN_H
#define BERNIE_DRAW_FIRE_LANTERN_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/*
 * ---- The Fire Lantern ----------------------------------------------------------------
 * Hand-painted in pixels (a gold band, lit from the upper right, with a ruby set in it). On the floor it hovers a
 * pixel or two over a small stone, rocking gently, with a warm fire glow pulsing about it and a little flame licking
 * up from the gem, so it can be found in the gloom. In his hand it is a small lantern on his fist; casting thrusts it
 * forward and flares it.
 */
void draw_fire_lantern_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item,
                         int origin_x, int view_w, float time);

void draw_held_fire_lantern(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x,
                         float time);

#endif /* BERNIE_DRAW_FIRE_LANTERN_H */
