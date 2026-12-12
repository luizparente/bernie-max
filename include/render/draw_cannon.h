/*
 * draw_cannon.[ch] - The Peppermint Pop Cannon of Gingerbread Village: the gift box it waits in, the little cannon on his fist and the two things it fires.
 *
 * The box is candy-red paper with cream dots, a mint ribbon and a bow, hovering a pixel or two over a stone with a golden glow and a twinkle, so it is found in the
 * dark of the underpass. On his fist it is a short peppermint-striped barrel with a mint muzzle ring: it kicks back when it fires, and while fire is held it gathers a
 * ring of sparkle at the muzzle that tightens as the charge fills and flashes when it is full. The disc it fires is a spinning peppermint wheel; the charged swirl is
 * a bigger spiral of mint, cream and pink; where either ends it pops as a ring of sparkles. Lit from the upper right like everything else, outlined like the rest of
 * the game's props. Painted per pixel, no art files.
 */
#ifndef BERNIE_DRAW_CANNON_H
#define BERNIE_DRAW_CANNON_H

#include <SDL.h>

#include "presentation/fx.h"
#include "render/sprites.h"
#include "world/game.h"

/* The gift box on the floor, if the level's lantern pickup is the cannon (nothing otherwise). */
void draw_cannon_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

/* The cannon on his fist, if that is what he holds. */
void draw_held_cannon(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time);

/* The disc or the swirl in flight (or popping): the game's fireball when it is not a flame. */
void draw_cannon_shot(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, float time);

#endif /* BERNIE_DRAW_CANNON_H */
