/*
 * draw_harpoon.[ch] - The Narwhal Harpoon of Arctic Falls: its pickup (the tusk lashed to a fisherman's sled, with a pillar of icy light and a bobbing arrow so it cannot be missed), in his hand, and in flight.
 * Hand-pixelled (harpoon_art.h), one pixel of shaft thick. No art files.
 */
#ifndef BERNIE_DRAW_HARPOON_H
#define BERNIE_DRAW_HARPOON_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The pickup, if the level's lantern pickup is the harpoon (nothing otherwise). */
void draw_harpoon_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

/* The harpoon in his hand, if that is what he holds and none is out. */
void draw_held_harpoon(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

/* The harpoon in flight (the game's fireball when its kind is a harpoon's). */
void draw_harpoon_flight(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_HARPOON_H */
