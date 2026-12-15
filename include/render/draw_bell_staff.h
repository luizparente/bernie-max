/*
 * draw_bell_staff.[ch] - The Winter Staff: planted upright in the snow at the end of the Moonlit Approach (a soft silver glow round its bell), and in his hand (the bell
 * trembling as he charges it, swinging as he rings it, its glow growing with the charge).
 */
#ifndef BERNIE_DRAW_BELL_STAFF_H
#define BERNIE_DRAW_BELL_STAFF_H

#include <SDL.h>

#include "items/fire_lantern.h"
#include "player/player.h"
#include "render/sprites.h"

void draw_bell_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

void draw_held_bell(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time);

#endif /* BERNIE_DRAW_BELL_STAFF_H */
