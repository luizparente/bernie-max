/*
 * draw_reins.[ch] - The Whip (code name: the Golden Reins): the coiled whip hanging on its peg on the hayloft's deck (a timber post, a glow, a bobbing arrow and glints), the handle in his fist with a coil at his hip while he
 * holds it, and the lash in flight (draw_whip_lash.h: a braided leather lash with a wave running out along it, a red popper, a crack at the end of its reach). Hand-shaded art (whip_art), the project's ink and the light from the upper right.
 */
#ifndef BERNIE_DRAW_REINS_H
#define BERNIE_DRAW_REINS_H

#include <SDL.h>
#include <stdbool.h>

#include "items/fire_lantern.h"
#include "player/player.h"
#include "render/sprites.h"
#include "world/game.h"

void draw_reins_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);
/* `lash_out`: the lash is in the air or he hangs from it, so only the handle is in his fist (otherwise the coil rests at his hip). */
void draw_held_reins(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time, bool lash_out);

/* The flying lasso, if that is what is in the air (nothing otherwise). */
void draw_lasso(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_REINS_H */
