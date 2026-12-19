/*
 * draw_mine_cart.[ch] - The Rail Run's minecart and track: two rails with sleepers along the floor from the board to the bay, and the cart he rides: an iron-banded ore tub on two wheels, riveted, rust at the
 * rim, a headlamp on its nose that throws warm light forward (the light itself is mine_light.c's). The cart's rear and floor are drawn behind him and its front plate in front, so he stands IN it. Render only.
 */
#ifndef BERNIE_DRAW_MINE_CART_H
#define BERNIE_DRAW_MINE_CART_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The track, on the floor under everything. */
void draw_mine_rails(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w);

/* Who sits in a cart: both he and his sister ride one (the user, 2026-12-18: "both Bernie and Claire must get on the mine wagon"), the same tub under each. */
typedef enum MineRider {
    MINE_RIDER_BERNIE,
    MINE_RIDER_CLAIRE
} MineRider;

/* The cart behind its rider (its inside, its wheels and rail), and the front plate and headlamp in front of them. Nothing is drawn when that one is not riding. */
void draw_mine_cart_back(SDL_Renderer *renderer, const Game *game, MineRider rider, int origin_x, float time);
void draw_mine_cart_front(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, MineRider rider, int origin_x, float time);

#endif /* BERNIE_DRAW_MINE_CART_H */
