/*
 * draw_holly_shield.[ch] - The Holly Shield of the Snow Fort (the user's brief, 2026-12-20): a round wooden shield with a holly-leaf rim, red berries and a silver star at its boss; it hangs on a
 * weapon rack at the far end of the courtyard (the pickup), is carried at his side, raised in front of him when fire is held, thrust forward in a dash, and flashes a spark where a projectile
 * glances off it. Hand-painted, lit from the upper right like everything else. No art files.
 */
#ifndef BERNIE_DRAW_HOLLY_SHIELD_H
#define BERNIE_DRAW_HOLLY_SHIELD_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The pickup on its rack, if the level's lantern pickup is the shield (nothing otherwise). */
void draw_shield_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

/* The shield in his hand, if that is what he holds (down at his side, raised, or dashing). */
void draw_held_shield(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time);

#endif /* BERNIE_DRAW_HOLLY_SHIELD_H */
