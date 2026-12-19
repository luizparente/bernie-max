/*
 * draw_miner_torch.[ch] - The Miner's Torch (Abandoned Mine's lantern-slot item): a short pitch-and-rag torch on a wooden haft with an iron collar, a living flame on its head. Standing on a ledge it
 * bobs and spits sparks; in his hand a cast thrusts it forward. What it throws is painted here too: the lobbed ball of flame with its embers, the patch of fire that burns where it lands (it shrinks as it dies),
 * and the held, longer jet that licks along the tunnel. Render only.
 */
#ifndef BERNIE_DRAW_MINER_TORCH_H
#define BERNIE_DRAW_MINER_TORCH_H

#include <SDL.h>

#include "items/fire_lantern.h"
#include "render/sprites.h"
#include "world/game.h"

void draw_torch_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

void draw_held_torch(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time);

/* The ball, the burning patch or the jet (what `game->fireball` is, when it is one of the torch's); false when it is another kind. */
bool draw_torch_fire(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fireball *ball, int origin_x, float time);

/* One tongue of flame standing on (x, base_y), `h` tall and `w` wide: rim, body and hot core, wavering with `time`. Shared with the cart's lamp and the cave-in's torch bracket. */
void paint_torch_flame(SDL_Renderer *renderer, int x, int base_y, int w, int h, float time, float seed);

#endif /* BERNIE_DRAW_MINER_TORCH_H */
